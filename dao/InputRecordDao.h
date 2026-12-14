#pragma once
// =============================================================================
// dao/InputRecordDao.h —— 操作 input_record 表（一次仿真的来客原始记录）
// -----------------------------------------------------------------------------
// 这张表只在「重新回放某一天的来客」时才有用：把当时生成的客户原样存下来，
// 以后想复现那次实验，不用重新随机，直接读这些记录即可。
// 所以它主要是批量写（batchInsert），很少单条查。
// =============================================================================

#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/InputRecord.h"

namespace neu {
namespace bank {
namespace dao {

class InputRecordDao : public BaseDaoImpl<entity::InputRecord> {
public:
    InputRecordDao() : BaseDaoImpl("input_record") {}

protected:
    int idOf(const entity::InputRecord& e) const { return e.id; }
    void assignId(entity::InputRecord& e, int id) const { e.id = id; }

    Columns toRow(const entity::InputRecord& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("arrive_time"), std::to_string(e.arriveTime)));
        cols.push_back(std::make_pair(std::string("type"), std::to_string(entity::typeCode(e.type))));
        cols.push_back(std::make_pair(std::string("duration"), std::to_string(e.duration)));
        cols.push_back(std::make_pair(std::string("has_duration"), e.hasDuration ? "1" : "0"));
        return cols;
    }

    entity::InputRecord fromRow(const Row& r) const {
        entity::InputRecord e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.arriveTime = getI(r, "arrive_time");
        e.type = (getI(r, "type") == 1) ? entity::ServiceType::Special
                                        : entity::ServiceType::General;
        e.duration = getI(r, "duration");
        e.hasDuration = getB(r, "has_duration");
        return e;
    }
};

} // dao
} // bank
} // neu