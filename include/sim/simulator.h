#pragma once

#include <functional>
#include <utility>
#include <vector>

#include "bank/ordered_list.h"
#include "bank/queue.h"
#include "bank/types.h"
#include "ui/stats.h"

namespace bank {

// 预留接口：本阶段只给 FCFS 默认实现。
// 后续接 B1 堆版事件驱动与四策略对比时，只替换此实现，不改主循环。
class IScheduler {
public:
    virtual ~IScheduler() = default;
    // 返回 0 = 从一般队列叫号，1 = 从特殊队列叫号，-1 = 本分钟不叫号
    virtual int pickQueue(const CustomerQueue& general,
                          const CustomerQueue& special,
                          const std::vector<Window>& windows,
                          int now) = 0;
};

class FifoScheduler : public IScheduler {
public:
    int pickQueue(const CustomerQueue& general,
                  const CustomerQueue& special,
                  const std::vector<Window>& windows,
                  int now) override;
};

// 课题要求：逐分钟时间片模拟（本阶段基线版，脱离 B1 可独立验收）。
// TODO(乙)：实现 run / step 的完整状态机与营业终止边界。
class BankSimulator {
public:
    explicit BankSimulator(Config cfg);

    void setCustomers(std::vector<Customer> customers);
    void setScheduler(IScheduler* scheduler);
    void setStateHook(std::function<void(const Customer&)> hook); // 丙的统计接这里

    void run();             // 跑完一整天
    void step(int minute);  // 推进一分钟

    const Statistics& statistics() const { return stats_; }
    const std::vector<Window>& windows() const { return windows_; }
    const Config& config() const { return cfg_; }

private:
    Config cfg_;
    std::vector<Customer> customers_;
    CustomerQueue generalQueue_;
    CustomerQueue specialQueue_;
    OrderedCustomerList customerIndex_;     // 按 arriveTime 有序的客户总表
    std::vector<Window> windows_;
    Statistics stats_;
    FifoScheduler defaultScheduler_;
    IScheduler* scheduler_ = nullptr;
    std::function<void(const Customer&)> stateHook_;
};

} // namespace bank
