#pragma once
// 业务层 · 甲 · S1 输入与配置域
#include <string>
#include "entity/SimulationConfig.h"

namespace neu::bank::service {

class ConfigService {
public:
    entity::SimulationConfig load(const std::string& path);
    bool save(const std::string& path, const entity::SimulationConfig& cfg);
    bool validate(const entity::SimulationConfig& cfg, std::string* error) const;
    entity::SimulationConfig defaults() const;
};

} // namespace neu::bank::service
