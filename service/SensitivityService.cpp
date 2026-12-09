#include "service/SensitivityService.h"

#include <algorithm>
#include "dao/SensitivityRowDao.h"
#include "service/BankService.h"
#include "service/InputSourceService.h"
#include "service/StatisticsService.h"

namespace neu::bank::service {

std::vector<entity::SensitivityRow> SensitivityService::runRange(
        int minWindows, int maxWindows, entity::SimulationConfig base) {
    std::vector<entity::SensitivityRow> out;
    dao::SensitivityRowDao dao;
    for (int w = minWindows; w <= maxWindows; ++w) {
        entity::SimulationConfig cfg = base;
        cfg.windowCount = w;
        cfg.specialWindowCount = std::min(base.specialWindowCount, w);

        BankService bank(cfg);                       // 调乙的冻结接口 BankService::run()
        auto records = InputSourceService::random(cfg, 20);
        bank.loadRecords(records);
        auto result = bank.run();
        StatisticsService stats;
        auto report = stats.buildReport(result);

        entity::SensitivityRow row;
        row.windows = w;
        row.specialWindows = cfg.specialWindowCount;
        row.report = report;
        out.push_back(row);
        dao.insert(row);
    }
    return out;
}

} // namespace neu::bank::service
