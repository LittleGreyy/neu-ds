#pragma once
// 业务层 · 甲 · S1 输入与配置域（随机输入：泊松到达 + 时长随机）
#include <string>
#include <vector>
#include "service/InputSourceService.h"

namespace neu::bank::service {

class RandomInputStrategy : public InputSourceService {
public:
    std::string describe() const override;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) override;
    std::vector<entity::InputRecord> prepareWithCount(const entity::SimulationConfig& cfg, int count);
};

} // namespace neu::bank::service
