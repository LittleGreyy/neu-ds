#pragma once
// 操作实体层 · 乙 · 对应表 `customer`
// 4 个冻结修正接口（逻辑删除）
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/Customer.h"

namespace neu::bank::dao {

class CustomerDao : public BaseDaoImpl<entity::Customer> {
public:
    CustomerDao() : BaseDaoImpl("customer") {}
    // ↓↓ 四个冻结接口：乙实现、丙(HistoryService)只调用不改签名 —— 唯一跨切片 DAO 调用点
    std::optional<entity::Customer> findByTicket(int ticket) const {
        for (const auto& c : this->rows_) if (c.ticket == ticket && !c.isDeleted) return c;
        return std::nullopt;
    }
    bool updateDwell(int ticket, int newDwell) {
        for (auto& c : this->rows_) {
            if (c.ticket == ticket) { c.plannedDuration = newDwell; return true; }
        }
        return false;
    }
    bool relabelType(int ticket, entity::ServiceType t) {
        for (auto& c : this->rows_) {
            if (c.ticket == ticket) { c.type = t; return true; }
        }
        return false;
    }
    bool logicDelete(int ticket) {
        for (auto& c : this->rows_) {
            if (c.ticket == ticket) { c.isDeleted = true; return true; }
        }
        return false;
    }
protected:
    int idOf(const entity::Customer& e) const override { return e.id; }
    bool logicalDelete() const override { return true; }
    void markDeleted(entity::Customer& c) override { c.isDeleted = true; }};

} // namespace neu::bank::dao
