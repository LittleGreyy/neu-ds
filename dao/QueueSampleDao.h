#pragma once
// =============================================================================
// dao/QueueSampleDao.h —— 操作 queue_sample 表（每分钟的队长采样）
// -----------------------------------------------------------------------------
// 这张表的行数 = 观测分钟数（480 分钟就 480 行），
// 是「批量写」的典型场景：一次仿真只在最后统一 batchInsert 一次。
// =============================================================================

#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/QueueSample.h"

namespace neu {
namespace bank {
namespace dao {

class QueueSampleDao : public BaseDaoImpl<entity::QueueSample> {
public:
    QueueSampleDao() : BaseDaoImpl("queue_sample") {}

protected:
    int idOf(const entity::QueueSample& e) const { return e.id; }
    void assignId(entity::QueueSample& e, int id) const { e.id = id; }

    Columns toRow(const entity::QueueSample& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("time"), std::to_string(e.time)));
        cols.push_back(std::make_pair(std::string("general_size"), std::to_string(e.generalSize)));
        cols.push_back(std::make_pair(std::string("special_size"), std::to_string(e.specialSize)));
        return cols;
    }

    entity::QueueSample fromRow(const Row& r) const {
        entity::QueueSample e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.time = getI(r, "time");
        e.generalSize = getI(r, "general_size");
        e.specialSize = getI(r, "special_size");
        return e;
    }
};

} // dao
} // bank
} // neu