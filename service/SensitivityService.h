#pragma once
// 业务层 · 丙 · S3 统计与数据服务域（窗口数敏感性对比）
#include <vector>
#include "entity/SensitivityRow.h"
#include "entity/SimulationConfig.h"

namespace neu::bank::service {

class SensitivityService {
public:
    std::vector<entity::SensitivityRow> runRange(int minWindows, int maxWindows,
                                                  entity::SimulationConfig base);
};

} // namespace neu::bank::service
