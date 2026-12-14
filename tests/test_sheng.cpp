// =============================================================================
// tests/test_sheng.cpp —— 统计与数据服务域自检（丙这块）
// -----------------------------------------------------------------------------
// 覆盖：
//   ① 报表计算：平均数、样本标准差、分时桶、利用率
//   ② 报表落库再读回，字段对不对
//   ③ 三行统计 + Top-N
//   ④ 历史查询 + 人工修正 + 审计流水
//   ⑤ 敏感性分析跑两轮，对比行能落库
//
// 期望值都是纸上算得出来的（见每个 check 前的算式），不是「跑出来多少写多少」。
// =============================================================================

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "dao/CustomerDao.h"
#include "dao/DBUtil.h"
#include "dao/HistoryCorrectionDao.h"
#include "dao/HourBucketDao.h"
#include "dao/ReportDao.h"
#include "dao/SensitivityRowDao.h"
#include "dao/TypeStatDao.h"
#include "entity/Customer.h"
#include "entity/SimulationConfig.h"
#include "entity/SimulationReport.h"
#include "entity/SimulationResult.h"
#include "service/HistoryService.h"
#include "service/SensitivityService.h"
#include "service/StatisticsService.h"

using namespace neu::bank;

static int g_failed = 0;

// 断言失败不中断，继续跑后面的用例 —— 一次能看到所有问题
static void check(bool ok, const std::string& name) {
    if (ok) {
        std::cout << "[OK]   " << name << "\n";
    } else {
        std::cout << "[FAIL] " << name << "\n";
        g_failed = g_failed + 1;
    }
}

static bool near(double a, double b, double tol) {
    return std::fabs(a - b) <= tol;
}

// -----------------------------------------------------------------------------
// 手工造一份仿真结果：
//   客户 1：一般，480 到，482 开始，485 结束 → 等待 2，逗留 5
//   客户 2：一般，481 到，485 开始，489 结束 → 等待 4，逗留 8
//   客户 3：特殊，482 到，483 开始，495 结束 → 等待 1，逗留 13
// -----------------------------------------------------------------------------
static entity::SimulationResult makeResult() {
    entity::SimulationResult r;
    r.id = 7;
    r.totalArrived = 3;
    r.observationMinutes = 420;      // 480 ~ 900
    r.peakGeneral = 4;
    r.peakSpecial = 2;
    r.generalQueueArea = 100.0;      // 平均队长 = 100 / 420
    r.specialQueueArea = 20.0;

    entity::Customer c1;
    c1.id = 1;
    c1.runId = 7;
    c1.ticket = 1;
    c1.type = entity::ServiceType::General;
    c1.arriveTime = 480;
    c1.startTime = 482;
    c1.endTime = 485;
    c1.windowId = 1;
    c1.plannedDuration = 5;
    c1.state = entity::CustomerState::Done;

    entity::Customer c2;
    c2.id = 2;
    c2.runId = 7;
    c2.ticket = 2;
    c2.type = entity::ServiceType::General;
    c2.arriveTime = 481;
    c2.startTime = 485;
    c2.endTime = 489;
    c2.windowId = 1;
    c2.plannedDuration = 8;
    c2.state = entity::CustomerState::Done;

    entity::Customer c3;
    c3.id = 3;
    c3.runId = 7;
    c3.ticket = 3;
    c3.type = entity::ServiceType::Special;
    c3.arriveTime = 482;
    c3.startTime = 483;
    c3.endTime = 495;
    c3.windowId = 2;
    c3.plannedDuration = 12;
    c3.state = entity::CustomerState::Done;

    r.customers.push_back(c1);
    r.customers.push_back(c2);
    r.customers.push_back(c3);

    // 一个窗口，忙了 420 分钟 → 利用率 100%
    entity::WindowSnapshot w;
    w.specialCapable = true;
    w.servedGeneral = 2;
    w.servedSpecial = 1;
    w.busyMinutes = 420;
    r.windows.push_back(w);

    return r;
}

int main() {
    // 内存后端（不连数据库）
    dao::DBUtil::instance().connect(dao::DbConfig());
    check(dao::DBUtil::instance().usingMysql() == false, "存储后端：内存");

    entity::SimulationConfig cfg;
    cfg.openMinute = 480;
    cfg.closeMinute = 900;

    entity::SimulationResult result = makeResult();

    // =========================================================================
    // ① 报表计算
    // =========================================================================
    service::StatisticsService stats;
    entity::SimulationReport rep = stats.buildReport(result, cfg);

    check(rep.totalArrived == 3, "到达 3 人");
    check(rep.totalServed == 3, "办结 3 人");
    check(rep.totalUnserved == 0, "未办 0 人");

    // 一般：(2+4)/2 = 3 分钟等待；(5+8)/2 = 6.5 分钟逗留
    check(near(rep.general.count, 2, 0) && near(rep.general.avgWait(), 3.0, 1e-9),
          "一般业务平均等待 3 分钟");
    check(near(rep.general.avgDwell(), 6.5, 1e-9), "一般业务平均逗留 6.5 分钟");

    // 特殊：等待 1，逗留 13
    check(near(rep.special.avgWait(), 1.0, 1e-9), "特殊业务平均等待 1 分钟");
    check(near(rep.special.avgDwell(), 13.0, 1e-9), "特殊业务平均逗留 13 分钟");

    // 总体：等待 (2+4+1)/3 = 7/3；逗留 (5+8+13)/3 = 26/3
    check(near(rep.all.avgWait(), 7.0 / 3.0, 1e-9), "总体平均等待 7/3 分钟");
    check(near(rep.all.avgDwell(), 26.0 / 3.0, 1e-9), "总体平均逗留 26/3 分钟");

    // 样本标准差：均值 26/3，
    //   方差 = [(5-26/3)^2 + (8-26/3)^2 + (13-26/3)^2] / 2 = 49/3
    //   标准差 = sqrt(49/3) ≈ 4.04145
    check(near(rep.all.sdDwell(), std::sqrt(49.0 / 3.0), 1e-9),
          "逗留样本标准差 sqrt(49/3)");

    check(rep.lastLeaveTime == 495, "最后离开时刻 495");

    // 三个人都在第 0 小时（480/481/482 都落在 480~540 这一桶）
    check(rep.hourly.size() == 1, "分时桶只有 1 个");
    if (rep.hourly.size() == 1) {
        check(rep.hourly[0].generalCount == 2 && rep.hourly[0].specialCount == 1,
              "第 0 小时：一般 2 人、特殊 1 人");
    }

    // 平均队长 = 面积 / 观测分钟 = 100/420、20/420
    check(near(rep.avgQueueGeneral, 100.0 / 420.0, 1e-9), "普通队列平均 100/420 人");
    check(near(rep.avgQueueSpecial, 20.0 / 420.0, 1e-9), "特殊队列平均 20/420 人");
    check(near(rep.windowUtilization, 1.0, 1e-9), "窗口利用率 100%");

    // =========================================================================
    // ② 报表落库再读回
    // =========================================================================
    dao::ReportDao reportDao;
    int reportId = reportDao.saveReport(rep);
    check(reportId > 0, "报表落库拿到主键");

    std::optional<entity::SimulationReport> back = reportDao.findLatestByRunId(7);
    check(back.has_value(), "按 runId 能查回报表");
    if (back.has_value()) {
        entity::SimulationReport b = back.value();
        check(b.runId == 7, "runId 读回正确");
        check(b.totalArrived == 3 && b.totalServed == 3, "人数读回正确");
        check(near(b.avgQueueGeneral, 100.0 / 420.0, 1e-6), "平均队长读回正确");
        check(near(b.windowUtilization, 1.0, 1e-6), "利用率读回正确");
        check(b.openMinute == 480 && b.closeMinute == 900, "时间窗读回正确");
    }

    // =========================================================================
    // ③ 三行统计 + Top-N
    // =========================================================================
    dao::TypeStatDao typeDao;
    int rows = typeDao.saveOfReport(rep.general, rep.special, rep.all);
    check(rows == 3, "类型统计写入 3 行");

    std::vector<entity::TypeStat> top = typeDao.findTopByDwell(7, 2);
    check(top.size() == 2, "Top-2 取到 2 行");
    if (top.size() == 2) {
        check(top[0].category == "special", "平均逗留最高的是特殊业务（13 > 8.67）");
        check(top[1].category == "all", "第二名是总体（8.67 > 6.5）");
    }

    // =========================================================================
    // ④ 分时桶
    // =========================================================================
    dao::HourBucketDao hourDao;
    int hourRows = hourDao.batchInsert(rep.hourly, 7);
    check(hourRows == 1, "分时桶写入 1 行");

    std::vector<entity::HourBucket> buckets = hourDao.listByHour(7);
    check(buckets.size() == 1 && buckets[0].total() == 3, "分时桶读回：总人数 3");

    // =========================================================================
    // ⑤ 历史查询与人工修正
    // =========================================================================
    dao::CustomerDao customerDao;
    dao::HistoryCorrectionDao correctionDao;
    customerDao.batchInsert(result.customers, 7);

    service::HistoryService history(customerDao, correctionDao);

    check(history.findByTicket(1).has_value(), "按票号查到客户 1");
    check(history.findByType(entity::ServiceType::General).size() == 2, "一般客户 2 人");
    check(history.findByWindow(1).size() == 2, "1 号窗口服务过 2 人");
    check(history.pending().size() == 0, "没有未办结的");

    std::vector<entity::Customer> longest = history.topByDwell(2);
    check(longest.size() == 2 && longest[0].ticket == 3, "逗留最久的是票号 3");

    // 改办理时长：5 → 6
    check(history.correctDwell(1, 6, "客户临时加办业务") == true, "修改办理时长成功");
    check(history.findByTicket(1).value().plannedDuration == 6, "改完读回是 6 分钟");

    // 改类型：特殊 → 一般
    check(history.relabelType(3, entity::ServiceType::General, "录错类型") == true, "修改类型成功");
    check(history.findByTicket(3).value().type == entity::ServiceType::General, "改完读回是一般");

    // 作废票号 2
    check(history.removeRecord(2, "重复录入") == true, "作废记录成功");
    check(history.findByTicket(2).has_value() == false, "作废后查不到了");

    check(history.corrections().size() == 3, "审计流水 3 条");
    if (history.corrections().size() == 3) {
        check(history.corrections()[0].field == "plannedDuration", "第 1 条改的是 plannedDuration");
        check(history.corrections()[0].oldValue == "5", "旧值是 5");
        check(history.corrections()[0].newValue == "6", "新值是 6");
        check(history.corrections()[2].field == "isDeleted", "第 3 条是逻辑删除");
    }

    // =========================================================================
    // ⑥ 敏感性分析
    // =========================================================================
    dao::ReportDao sReportDao;
    dao::SensitivityRowDao sRowDao;
    service::SensitivityService sensitivity(sReportDao, sRowDao);

    entity::SimulationConfig scfg;
    scfg.windowCount = 2;
    scfg.specialWindowCount = 1;
    scfg.openMinute = 480;
    scfg.closeMinute = 900;
    scfg.generalArrivalMean = 4.0;
    scfg.specialArrivalMean = 12.0;
    scfg.seed = 20261209;

    std::vector<entity::SensitivityRow> curve =
        sensitivity.runRange(2, 3, scfg, 1001, 30);

    check(curve.size() == 2, "敏感性分析跑了 2 轮");
    if (curve.size() == 2) {
        check(curve[0].windows == 2 && curve[1].windows == 3, "窗口数是 2 和 3");
        check(curve[0].reportId > 0, "每行都关联到报表");
        check(curve[0].report.all.count > 0, "每轮都真的有人办完");
    }

    std::vector<entity::SensitivityRow> stored = sRowDao.listByWindows(1001);
    check(stored.size() == 2, "对比行按批次查回 2 行");
    if (stored.size() == 2) {
        check(stored[0].windows == 2, "读回后仍按窗口数升序");
    }

    // =========================================================================
    std::cout << "\n";
    if (g_failed == 0) {
        std::cout << "全部通过。\n";
        return 0;
    }
    std::cout << "失败 " << g_failed << " 项。\n";
    return 1;
}