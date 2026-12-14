#pragma once
// =============================================================================
// dao/ReportDao.h —— 操作 simulation_report 表（报表主表）
// -----------------------------------------------------------------------------
// 报表 14 列全是数字，一条 SQL 就能写完。
// 注意报表里那三个 TypeStat 和 hourly 分时桶不在这张表里：
//   它们分别归 type_stat 表和 hour_bucket 表，按 run_id 关联。
//   所以这里 fromRow 读回来的报表，general/special/all 是空的 —— 需要调用方
//   再去那两个 Dao 把明细捞回来拼上。Dao 只碰一张表，这是边界。
//
// saveReport() 返回自增 id：敏感性分析要靠这个 id 做外键（report_id），
// 如果只返回 bool，sensitivity_row.report_id 永远是 0，点进去查不到详情。
// =============================================================================

#include <optional>
#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/SimulationReport.h"

namespace neu {
namespace bank {
namespace dao {

class ReportDao : public BaseDaoImpl<entity::SimulationReport> {
public:
    ReportDao() : BaseDaoImpl("simulation_report") {}

    // 保存一份报表，返回主键（0 表示失败）
    int saveReport(const entity::SimulationReport& rep) {
        return this->insert(rep);
    }

    // 取某次仿真最新的那份报表
    std::optional<entity::SimulationReport> findLatestByRunId(int runId) const {
        // 从后往前找：最后插入的就是最新的
        for (int i = (int)rows_.size() - 1; i >= 0; i--) {
            if (rows_[i].runId == runId) {
                return rows_[i];
            }
        }

        if (DBUtil::instance().usingMysql()) {
            std::string sql = "SELECT * FROM " + ident(table_)
                            + " WHERE run_id=" + std::to_string(runId)
                            + " ORDER BY id DESC LIMIT 1";
            std::vector<Row> rs = DBUtil::instance().query(sql);
            if (rs.size() > 0) {
                return fromRow(rs[0]);
            }
        }
        return std::nullopt;
    }

protected:
    int idOf(const entity::SimulationReport& e) const { return e.id; }
    void assignId(entity::SimulationReport& e, int id) const { e.id = id; }

    Columns toRow(const entity::SimulationReport& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("open_minute"), std::to_string(e.openMinute)));
        cols.push_back(std::make_pair(std::string("close_minute"), std::to_string(e.closeMinute)));
        cols.push_back(std::make_pair(std::string("observation_minutes"), std::to_string(e.observationMinutes)));
        cols.push_back(std::make_pair(std::string("last_leave_time"), std::to_string(e.lastLeaveTime)));
        cols.push_back(std::make_pair(std::string("total_arrived"), std::to_string(e.totalArrived)));
        cols.push_back(std::make_pair(std::string("total_served"), std::to_string(e.totalServed)));
        cols.push_back(std::make_pair(std::string("total_unserved"), std::to_string(e.totalUnserved)));
        cols.push_back(std::make_pair(std::string("peak_general"), std::to_string(e.peakGeneral)));
        cols.push_back(std::make_pair(std::string("peak_special"), std::to_string(e.peakSpecial)));
        cols.push_back(std::make_pair(std::string("avg_queue_general"), std::to_string(e.avgQueueGeneral)));
        cols.push_back(std::make_pair(std::string("avg_queue_special"), std::to_string(e.avgQueueSpecial)));
        cols.push_back(std::make_pair(std::string("window_utilization"), std::to_string(e.windowUtilization)));
        return cols;
    }

    entity::SimulationReport fromRow(const Row& r) const {
        entity::SimulationReport e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.openMinute = getI(r, "open_minute");
        e.closeMinute = getI(r, "close_minute");
        e.observationMinutes = getI(r, "observation_minutes");
        e.lastLeaveTime = getI(r, "last_leave_time");
        e.totalArrived = getI(r, "total_arrived");
        e.totalServed = getI(r, "total_served");
        e.totalUnserved = getI(r, "total_unserved");
        e.peakGeneral = getI(r, "peak_general");
        e.peakSpecial = getI(r, "peak_special");
        e.avgQueueGeneral = getD(r, "avg_queue_general");
        e.avgQueueSpecial = getD(r, "avg_queue_special");
        e.windowUtilization = getD(r, "window_utilization");
        // general / special / all / hourly 不在这张表，留空
        return e;
    }
};

} // dao
} // bank
} // neu