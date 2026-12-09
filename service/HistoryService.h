#pragma once
// 业务层 · 丙 · S3 统计与数据服务域
// 5 类查询 + 3 类人工修正；对 customer 表的写操作只能走乙冻结的 CustomerDao 四个接口。
#include <optional>
#include <string>
#include <vector>
#include "entity/Customer.h"
#include "entity/HistoryCorrection.h"

namespace neu::bank::service {

class HistoryService {
public:
    std::optional<entity::Customer> findByTicket(int ticket) const;
    std::optional<entity::Customer> findById(int id) const;
    std::vector<entity::Customer> findByType(entity::ServiceType type) const;
    std::vector<entity::Customer> findByWindow(int windowId) const;
    std::vector<entity::Customer> topByDwell(int n) const;
    std::vector<entity::Customer> pending() const;

    bool correctDwell(int ticket, int newDwell, const std::string& reason);
    bool relabelType(int ticket, entity::ServiceType type, const std::string& reason);
    bool removeRecord(int ticket, const std::string& reason);

    std::vector<entity::HistoryCorrection> corrections() const { return corrections_; }

private:
    void logCorrection(int ticket, const std::string& field,
                       const std::string& oldV, const std::string& newV,
                       const std::string& reason);
    std::vector<entity::HistoryCorrection> corrections_;
};

} // namespace neu::bank::service
