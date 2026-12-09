// History.h —— 数据仓库：保存最近一次仿真结果，提供查询与更新
//
// 需求(5)：可以查询和更新数据。
// 把“查询/更新”与“仿真”分离：仿真只负责产生冻结的结果，History 负责在其上
// 做检索与人工修正。修正后统计由 buildReport() 纯函数重算，不会污染原始算法。
#pragma once

#include <string>
#include <vector>

#include "bank/Customer.h"
#include "bank/Result.h"

namespace bank {

class History {
public:
    void setResult(SimulationResult r) {
        result_ = std::move(r);
        reloadIndex();
    }

    bool hasData() const { return hasData_; }
    const SimulationResult& result() const { return result_; }
    SimulationResult& result() { return result_; }
    void clear() {
        result_ = SimulationResult();
        hasData_ = false;
    }

    // ---- 查询 ----
    Customer* findByTicket(const std::string& ticket);
    Customer* findById(int id);
    std::vector<Customer*> findByType(ServiceType type);
    std::vector<Customer*> findByWindow(int windowId);
    // Top-K 逗留时间排行：内部用有序链表实现
    std::vector<Customer*> topByDwell(int k);
    // 仍在等候的客户（未办结）
    std::vector<Customer*> pending();

    // ---- 更新（人工修正异常数据，返回是否成功，msg 给出原因）----
    bool correctDwell(const std::string& ticket, double newDwellMinutes, std::string* msg);
    bool relabelType(const std::string& ticket, ServiceType newType, std::string* msg);
    bool removeRecord(const std::string& ticket, std::string* msg);

private:
    void reloadIndex();

    SimulationResult result_;
    bool hasData_ = false;
};

} // namespace bank
