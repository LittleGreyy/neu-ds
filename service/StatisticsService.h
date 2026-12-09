#pragma once
// 业务层 · 丙 · S3 统计与数据服务域
// buildReport 保持原纯函数口径；只用 Customer::dwellTime()，不用 waitTime()。
#include "entity/SimulationReport.h"
#include "entity/SimulationResult.h"

namespace neu::bank::service {

class StatisticsService {
public:
    entity::SimulationReport buildReport(const entity::SimulationResult& result);
    bool checkLittleLaw(const entity::SimulationReport& report) const;
};

} // namespace neu::bank::service
