#pragma once
// 操作实体层 · 甲 · 对应表 `simulation_config`
// findLatest() 配置快照
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/SimulationConfig.h"

namespace neu::bank::dao {

class ConfigDao : public BaseDaoImpl<entity::SimulationConfig> {
public:
    ConfigDao() : BaseDaoImpl("simulation_config") {}
    std::optional<entity::SimulationConfig> findLatest() const {
        if (this->rows_.empty()) return std::nullopt;
        return this->rows_.back();
    }
protected:
    int idOf(const entity::SimulationConfig& e) const override { return e.id; }
};

} // namespace neu::bank::dao
