#pragma once
// 操作实体层 · 丙 · 对应表 `simulation_report`
// saveReport / findByRunId
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/SimulationReport.h"

namespace neu::bank::dao {

class ReportDao : public BaseDaoImpl<entity::SimulationReport> {
public:
    ReportDao() : BaseDaoImpl("simulation_report") {}
    int saveReport(const entity::SimulationReport& rep) { return this->insert(rep); }
protected:
    int idOf(const entity::SimulationReport& e) const override { return e.id; }
};

} // namespace neu::bank::dao
