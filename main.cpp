// =============================================================================
// main.cpp —— 演示程序：把四层从头到尾跑一遍
// -----------------------------------------------------------------------------
// 顺序：
//   [0] 连数据库（没编译 MySQL 就是内存后端，照样能跑）
//   [1] 读配置 → 校验 → 存一份
//   [2] 生成来客 → 跑仿真 → 拿到结果
//   [3] 算报表 → 打印
//   [4] 落库（结果头 + 明细 + 报表 + 统计三行 + 分时桶）
//   [5] 历史查询 + 人工修正（会写审计流水）
//   [6] 敏感性分析：2~5 个窗口各跑一遍
//   [7] 打印一共生成了多少条 SQL
//
// 每一段都单独建自己需要的 Dao，用完就销毁 ——
// 这是内存后端的限制：Dao 里的 rows_ 就是数据本身，Dao 没了数据也没了。
// 真实项目里这些 Dao 会由更上层的「装配代码」统一创建并一直持有。
// =============================================================================

#include <iostream>
#include <string>
#include <vector>

#include "common/Clock.h"
#include "dao/CustomerDao.h"
#include "dao/DBUtil.h"
#include "dao/HistoryCorrectionDao.h"
#include "dao/HourBucketDao.h"
#include "dao/ReportDao.h"
#include "dao/SensitivityRowDao.h"
#include "dao/TypeStatDao.h"
#include "service/BankService.h"
#include "service/ConfigService.h"
#include "service/HistoryService.h"
#include "service/RandomInputStrategy.h"
#include "service/SensitivityService.h"
#include "service/SimulationRunService.h"
#include "service/StatisticsService.h"

using namespace neu::bank;

// 把报表打印成人能看的样子
static void printReport(const entity::SimulationReport& rep) {
    std::cout << "  营业时间      : " << common::Clock::formatHM(rep.openMinute)
              << " ~ " << common::Clock::formatHM(rep.closeMinute)
              << "（观测 " << rep.observationMinutes << " 分钟）\n";
    std::cout << "  到达 / 办结   : " << rep.totalArrived << " 人 / "
              << rep.totalServed << " 人（未办 " << rep.totalUnserved << " 人）\n";
    std::cout << "  平均等待      : 一般 " << rep.general.avgWait()
              << " 分钟，特殊 " << rep.special.avgWait()
              << " 分钟，总体 " << rep.all.avgWait() << " 分钟\n";
    std::cout << "  平均逗留      : 一般 " << rep.general.avgDwell()
              << " 分钟，特殊 " << rep.special.avgDwell()
              << " 分钟，总体 " << rep.all.avgDwell() << " 分钟\n";
    std::cout << "  逗留标准差    : " << rep.all.sdDwell() << " 分钟（样本标准差）\n";
    std::cout << "  队列峰值      : 一般 " << rep.peakGeneral
              << " 人，特殊 " << rep.peakSpecial << " 人\n";
    std::cout << "  平均队长      : 一般 " << rep.avgQueueGeneral
              << " 人，特殊 " << rep.avgQueueSpecial << " 人\n";
    std::cout << "  窗口利用率    : " << (rep.windowUtilization * 100.0) << " %\n";
}

int main() {
    std::cout << "========== 银行排队仿真（大一版） ==========\n\n";

    // ---------------------------------------------------------------- [0] 数据库
    dao::DbConfig dbCfg;
    if (dao::DBUtil::instance().connect(dbCfg) == false) {
        std::cout << "[0] 连接数据库失败：" << dao::DBUtil::instance().lastError() << "\n";
        std::cout << "    继续用内存后端跑。\n";
    }
    if (dao::DBUtil::instance().usingMysql()) {
        std::cout << "[0] 存储后端：MySQL（库 " << dbCfg.database << "）\n";
    } else {
        std::cout << "[0] 存储后端：内存（没开 NEU_DS_USE_MYSQL 或没装 MySQL）\n";
    }

    // ---------------------------------------------------------------- [1] 配置
    service::ConfigService configService;
    entity::SimulationConfig cfg = configService.load("data/sim_config.txt");

    std::string error;
    if (configService.validate(cfg, &error) == false) {
        std::cout << "[1] 配置不合法：" << error << "\n";
        return 1;
    }
    std::cout << "[1] 配置：" << cfg.summary() << "\n";

    configService.save("data/sim_config_out.txt", cfg);

    // ---------------------------------------------------------------- [2] 仿真
    service::RandomInputStrategy input;
    std::vector<entity::InputRecord> records = input.prepare(cfg);
    std::cout << "[2] 来客：" << records.size() << " 人（" << input.describe() << "）\n";

    service::BankService bank(cfg);
    bank.loadRecords(records);
    entity::SimulationResult result = bank.run();

    std::cout << "    事件 " << result.eventLog.size() << " 条，"
              << "队列采样 " << result.queueTimeline.size() << " 个，"
              << "窗口 " << result.windows.size() << " 个\n";

    // ---------------------------------------------------------------- [3] 报表
    service::StatisticsService statistics;
    entity::SimulationReport report = statistics.buildReport(result, cfg);

    std::cout << "\n[3] 报表：\n";
    printReport(report);

    std::cout << "    利特尔法则校验：";
    if (statistics.checkLittleLaw(report)) {
        std::cout << "通过（L 与 λW 的误差在 15% 以内）\n";
    } else {
        std::cout << "不通过（样本太少或参数极端，属正常现象）\n";
    }

    std::cout << "\n    分时客流：\n";
    for (int i = 0; i < (int)report.hourly.size(); i++) {
        std::cout << "      第 " << report.hourly[i].hour << " 小时（"
                  << common::Clock::formatHM(cfg.openMinute + report.hourly[i].hour * 60)
                  << " 起）：一般 " << report.hourly[i].generalCount
                  << " 人，特殊 " << report.hourly[i].specialCount
                  << " 人，合计 " << report.hourly[i].total() << " 人\n";
    }

    // ---------------------------------------------------------------- [4] 落库
    service::SimulationRunService runner;
    int runId = runner.runAndPersist(cfg, records);
    std::cout << "\n[4] 仿真结果已落库，runId = " << runId << "\n";

    dao::ReportDao reportDao;
    dao::TypeStatDao typeStatDao;
    dao::HourBucketDao hourDao;

    report.runId = runId;
    int reportId = reportDao.saveReport(report);

    typeStatDao.saveOfReport(report.general, report.special, report.all);
    hourDao.batchInsert(report.hourly, runId);

    std::cout << "    报表 id = " << reportId
              << "，类型统计 3 行，分时桶 " << report.hourly.size() << " 行\n";

    // ---------------------------------------------------------------- [5] 历史
    dao::CustomerDao customerDao;
    dao::HistoryCorrectionDao correctionDao;
    customerDao.batchInsert(result.customers, runId);

    service::HistoryService history(customerDao, correctionDao);

    std::cout << "\n[5] 历史查询与人工修正：\n";

    std::vector<entity::Customer> top = history.topByDwell(3);
    std::cout << "    逗留最久的 3 位：\n";
    for (int i = 0; i < (int)top.size(); i++) {
        std::cout << "      票号 " << top[i].ticket
                  << "，" << entity::typeName(top[i].type)
                  << "，到达 " << common::Clock::formatHM(top[i].arriveTime)
                  << "，逗留 " << top[i].dwellTime() << " 分钟\n";
    }

    std::cout << "    未办结：" << history.pending().size() << " 人\n";

    // 人工改一单：把 1 号客户的办理时长改成 6 分钟
    bool ok = history.correctDwell(1, 6, "客户临时加办业务，柜员确认");
    if (ok) {
        std::optional<entity::Customer> c = history.findByTicket(1);
        if (c.has_value()) {
            std::cout << "    已修改票号 1 的办理时长为 " << c.value().plannedDuration << " 分钟\n";
        }
    }

    std::cout << "    审计流水 " << history.corrections().size() << " 条：\n";
    for (int i = 0; i < (int)history.corrections().size(); i++) {
        const entity::HistoryCorrection& h = history.corrections()[i];
        std::cout << "      " << h.opTime << " 票号 " << h.ticket
                  << " " << h.field << "：" << h.oldValue << " → " << h.newValue
                  << "（" << h.reason << "）\n";
    }

    // ---------------------------------------------------------------- [6] 敏感性
    std::cout << "\n[6] 敏感性分析（2~5 个窗口，每轮 200 人）：\n";

    dao::ReportDao sensitivityReportDao;
    dao::SensitivityRowDao sensitivityRowDao;
    service::SensitivityService sensitivity(sensitivityReportDao, sensitivityRowDao);

    std::vector<entity::SensitivityRow> curve =
        sensitivity.runRange(2, 5, cfg, 1001, service::SensitivityService::kDefaultSampleSize);

    for (int i = 0; i < (int)curve.size(); i++) {
        std::cout << "      窗口 " << curve[i].windows
                  << " 个：平均等待 " << curve[i].report.all.avgWait()
                  << " 分钟，平均队长 " << curve[i].report.avgQueueGeneral
                  << " 人，利用率 " << (curve[i].report.windowUtilization * 100.0) << " %\n";
    }

    // ---------------------------------------------------------------- [7] SQL
    std::cout << "\n[7] 本次一共生成 SQL / 说明 " 
              << dao::DBUtil::instance().sqlLog().size() << " 条";
    if (dao::DBUtil::instance().usingMysql() == false) {
        std::cout << "（内存后端，只记录不执行）";
    }
    std::cout << "\n";

    const std::vector<std::string>& log = dao::DBUtil::instance().sqlLog();
    if ((int)log.size() > 0) {
        std::cout << "    最后一条：" << log[log.size() - 1] << "\n";
    }

    std::cout << "\n========== 演示结束 ==========\n";
    return 0;
}