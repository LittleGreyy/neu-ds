#pragma once
// =============================================================================
// dao/EventDao.h —— 操作 event 表（事件日志）
// -----------------------------------------------------------------------------
// 事件表只写不读（阅读时按 run_id 一次性取出来看）。
// 数据量按「人数 × 3」估算，几百到几千行，用 batchInsert 一次写完最省事。
// =============================================================================

#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/Event.h"

namespace neu {
namespace bank {
namespace dao {

class EventDao : public BaseDaoImpl<entity::Event> {
public:
    EventDao() : BaseDaoImpl("event") {}

protected:
    int idOf(const entity::Event& e) const { return e.id; }
    void assignId(entity::Event& e, int id) const { e.id = id; }

    Columns toRow(const entity::Event& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("time"), std::to_string(e.time)));
        cols.push_back(std::make_pair(std::string("seq"), std::to_string(e.seq)));
        cols.push_back(std::make_pair(std::string("kind"), std::to_string((int)e.kind)));
        cols.push_back(std::make_pair(std::string("customer_id"), std::to_string(e.customerId)));
        cols.push_back(std::make_pair(std::string("type"), std::to_string(entity::typeCode(e.type))));
        return cols;
    }

    entity::Event fromRow(const Row& r) const {
        entity::Event e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.time = getI(r, "time");
        e.seq = getI(r, "seq");
        e.kind = (entity::EventKind)getI(r, "kind");
        e.customerId = getI(r, "customer_id");
        e.type = (getI(r, "type") == 1) ? entity::ServiceType::Special
                                        : entity::ServiceType::General;
        return e;
    }
};

} // dao
} // bank
} // neu