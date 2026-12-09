#pragma once
// 业务层 · 甲 · S1 输入与配置域（人工输入：逐条录入 + 校验）
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>
#include "service/InputSourceService.h"

namespace neu::bank::service {

class ManualInputStrategy : public InputSourceService {
public:
    std::string describe() const override;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) override;
};

} // namespace neu::bank::service
