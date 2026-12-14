#include "service/SensitivityService.h"

#include "dao/ReportDao.h"
#include "dao/SensitivityRowDao.h"
#include "service/BankService.h"
#include "service/InputSourceService.h"
#include "service/StatisticsService.h"

namespace neu {
namespace bank {
namespace service {

SensitivityService::SensitivityService(dao::ReportDao& reports,
                                       dao::SensitivityRowDao& rows)
    : reportDao_(reports), rowDao_(rows) {
}

std::vector<entity::SensitivityRow> SensitivityService::runRange(
        int minWindows, int maxWindows, entity::SimulationConfig base) {
    return runRange(minWindows, maxWindows, base, 0, kDefaultSampleSize);
}

// -----------------------------------------------------------------------------
// 主流程：窗口数 w 从 min 扫到 max
// -----------------------------------------------------------------------------
std::vector<entity::SensitivityRow> SensitivityService::runRange(
        int minWindows, int maxWindows, entity::SimulationConfig base,
        int analysisRunId, int sampleSize) {
    std::vector<entity::SensitivityRow> out;

    if (sampleSize <= 0) sampleSize = kDefaultSampleSize;

    // 参数写反了也能跑：交换一下
    if (maxWindows < minWindows) {
        int tmp = minWindows;
        minWindows = maxWindows;
        maxWindows = tmp;
    }
    if (minWindows < 1) minWindows = 1;

    for (int w = minWindows; w <= maxWindows; w++) {
        // ---- ① 改窗口数 ----
        entity::SimulationConfig cfg = base;
        cfg.windowCount = w;

        if (cfg.specialWindowCount > w) {
            cfg.specialWindowCount = w;
        }
        if (cfg.specialWindowCount < 0) {
            cfg.specialWindowCount = 0;
        }

        // ---- ② 生成同一批客户（同一个 seed，同样的规则） ----
        std::vector<entity::InputRecord> records = InputSourceService::random(cfg, sampleSize);

        // ---- ③ 跑仿真 ----
        BankService bank(cfg);
        bank.loadRecords(records);
        entity::SimulationResult result = bank.run();

        // ---- ④ 算报表 ----
        StatisticsService stats;
        entity::SimulationReport report = stats.buildReport(result, cfg);
        report.runId = analysisRunId;

        // ---- ⑤ 报表先落库，拿到 id ----
        int reportId = reportDao_.insert(report);
        if (reportId == 0) {
            continue;       // 这一轮写失败，跳过（不写入 report_id=0 的坏行）
        }

        // ---- ⑥ 对比行落库 ----
        entity::SensitivityRow row;
        row.runId = analysisRunId;
        row.windows = w;
        row.specialWindows = cfg.specialWindowCount;
        row.reportId = reportId;
        row.report = report;

        int rowId = rowDao_.insert(row);
        if (rowId == 0) {
            continue;
        }
        row.id = rowId;

        out.push_back(row);
    }

    return out;
}

} // service
} // bank
} // neu