#pragma once
// =============================================================================
// dao/CustomerDao.h —— 操作 customer 表（客户流水）
// -----------------------------------------------------------------------------
// 除了通用的增删改查，它还多了 4 个「按票号找人」的方法。
// 为什么按票号而不是按 id：票号是对外的号码，柜员和客户嘴里说的都是它；
// id 是数据库内部用的，人记不住。
//
// 注意本类覆盖了 logicalDelete() = true：
//   删除客户时发的是 UPDATE is_deleted=1，不是 DELETE。
//   因为删掉之后报表就追不回这个人了，审计上也说不清。
// =============================================================================

#include <optional>
#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/Customer.h"

namespace neu {
namespace bank {
namespace dao {

class CustomerDao : public BaseDaoImpl<entity::Customer> {
public:
    CustomerDao() : BaseDaoImpl("customer") {}

    // 按票号查（内部会排除已逻辑删除的）
    std::optional<entity::Customer> findByTicket(int ticket) const {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].ticket == ticket && rows_[i].isDeleted == false) {
                return rows_[i];
            }
        }
        return std::nullopt;
    }

    // 人工修正：改办理时长
    bool updateDwell(int ticket, int newDwell) {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].ticket == ticket) {
                rows_[i].plannedDuration = newDwell;
                this->update(rows_[i]);       // 同步到数据库（如果有）
                return true;
            }
        }
        return false;
    }

    // 人工修正：改业务类型
    bool relabelType(int ticket, entity::ServiceType t) {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].ticket == ticket) {
                rows_[i].type = t;
                this->update(rows_[i]);
                return true;
            }
        }
        return false;
    }

    // 人工修正：作废一条记录（逻辑删除）
    bool logicDelete(int ticket) {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].ticket == ticket) {
                rows_[i].isDeleted = true;
                this->update(rows_[i]);
                return true;
            }
        }
        return false;
    }

protected:
    int idOf(const entity::Customer& e) const { return e.id; }
    void assignId(entity::Customer& e, int id) const { e.id = id; }

    // 删除时不发 DELETE，发 UPDATE is_deleted=1
    bool logicalDelete() const { return true; }

    // 内存副本也要跟着打标记
    void markDeleted(entity::Customer& c) { c.isDeleted = true; }

    Columns toRow(const entity::Customer& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("ticket"), std::to_string(e.ticket)));
        cols.push_back(std::make_pair(std::string("type"), std::to_string(entity::typeCode(e.type))));
        cols.push_back(std::make_pair(std::string("arrive_time"), std::to_string(e.arriveTime)));
        // start_time / end_time / window_id 可能是 -1（还没发生），照实存
        cols.push_back(std::make_pair(std::string("start_time"), std::to_string(e.startTime)));
        cols.push_back(std::make_pair(std::string("end_time"), std::to_string(e.endTime)));
        cols.push_back(std::make_pair(std::string("window_id"), std::to_string(e.windowId)));
        cols.push_back(std::make_pair(std::string("planned_duration"), std::to_string(e.plannedDuration)));
        cols.push_back(std::make_pair(std::string("state"), std::to_string((int)e.state)));
        cols.push_back(std::make_pair(std::string("is_deleted"), e.isDeleted ? "1" : "0"));
        return cols;
    }

    entity::Customer fromRow(const Row& r) const {
        entity::Customer e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.ticket = getI(r, "ticket");
        e.type = (getI(r, "type") == 1) ? entity::ServiceType::Special
                                        : entity::ServiceType::General;
        e.arriveTime = getI(r, "arrive_time");
        e.startTime = getI(r, "start_time", -1);
        e.endTime = getI(r, "end_time", -1);
        e.windowId = getI(r, "window_id", -1);
        e.plannedDuration = getI(r, "planned_duration");
        e.state = (entity::CustomerState)getI(r, "state");
        e.isDeleted = getB(r, "is_deleted");
        return e;
    }
};

} // dao
} // bank
} // neu