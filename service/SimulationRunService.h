#pragma once
// 业务层 · 乙 · S2 仿真与派号域（结果批量落库，产出 runId）
#include <string>
#include <vector>
#include "entity/SimulationConfig.h"
#include "entity/InputRecord.h"

namespace neu::bank::service {

class SimulationRunService {
public:
    int runAndPersist(const entity::SimulationConfig& cfg,
                      const std::vector<entity::InputRecord>& records);
};

} // namespace neu::bank::service
