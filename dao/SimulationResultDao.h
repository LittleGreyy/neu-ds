#pragma once
// 操作实体层 · 乙 · 对应表 `simulation_result`
// findByRunId
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/SimulationResult.h"

namespace neu::bank::dao {

class SimulationResultDao : public BaseDaoImpl<entity::SimulationResult> {
public:
    SimulationResultDao() : BaseDaoImpl("simulation_result") {}
    std::optional<entity::SimulationResult> findByRunId(int runId) const {
        for (const auto& r : this->rows_) if (r.id == runId) return r;
        return std::nullopt;
    }
protected:
    int idOf(const entity::SimulationResult& e) const override { return e.id; }
};

} // namespace neu::bank::dao
