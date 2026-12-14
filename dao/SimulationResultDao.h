#pragma once
// =============================================================================
// dao/SimulationResultDao.h —— 操作 simulation_result 表（一次仿真的结果头）
// -----------------------------------------------------------------------------
// 这张表一行代表一次仿真，主键 id 就是 run_id（所以查的时候用 id 查）。
//
// 只存「标量字段」：人数、峰值、面积、观测时长、用了哪份配置。
// 客户流水、事件日志这些大块数据在别的表里，不塞进这一行 ——
// 否则一行几十兆，查询会非常慢。
// =============================================================================

#include <optional>
#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/SimulationResult.h"

namespace neu {
namespace bank {
namespace dao {

class SimulationResultDao : public BaseDaoImpl<entity::SimulationResult> {
public:
    SimulationResultDao() : BaseDaoImpl("simulation_result") {}

    // 按 runId 查（runId 就是这行的 id）
    std::optional<entity::SimulationResult> findByRunId(int runId) const {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].id == runId) {
                return rows_[i];
            }
        }

        if (DBUtil::instance().usingMysql()) {
            std::string sql = "SELECT * FROM " + ident(table_)
                            + " WHERE id=" + std::to_string(runId);
            std::vector<Row> rs = DBUtil::instance().query(sql);
            if (rs.size() > 0) {
                return fromRow(rs[0]);
            }
        }
        return std::nullopt;
    }

protected:
    int idOf(const entity::SimulationResult& e) const { return e.id; }
    void assignId(entity::SimulationResult& e, int id) const { e.id = id; }

    Columns toRow(const entity::SimulationResult& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("config_id"), std::to_string(e.configId)));
        cols.push_back(std::make_pair(std::string("input_description"), quote(e.inputDescription)));
        cols.push_back(std::make_pair(std::string("input_file"), quote(e.inputFile)));
        cols.push_back(std::make_pair(std::string("peak_general"), std::to_string(e.peakGeneral)));
        cols.push_back(std::make_pair(std::string("peak_special"), std::to_string(e.peakSpecial)));
        cols.push_back(std::make_pair(std::string("general_queue_area"), std::to_string(e.generalQueueArea)));
        cols.push_back(std::make_pair(std::string("special_queue_area"), std::to_string(e.specialQueueArea)));
        cols.push_back(std::make_pair(std::string("observation_minutes"), std::to_string(e.observationMinutes)));
        cols.push_back(std::make_pair(std::string("total_arrived"), std::to_string(e.totalArrived)));
        return cols;
    }

    entity::SimulationResult fromRow(const Row& r) const {
        entity::SimulationResult e;
        e.id = getI(r, "id");
        e.configId = getI(r, "config_id");
        e.inputDescription = getS(r, "input_description");
        e.inputFile = getS(r, "input_file");
        e.peakGeneral = getI(r, "peak_general");
        e.peakSpecial = getI(r, "peak_special");
        e.generalQueueArea = getD(r, "general_queue_area");
        e.specialQueueArea = getD(r, "special_queue_area");
        e.observationMinutes = getI(r, "observation_minutes");
        e.totalArrived = getI(r, "total_arrived");
        return e;
    }
};

} // dao
} // bank
} // neu