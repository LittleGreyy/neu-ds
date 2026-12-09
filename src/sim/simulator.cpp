#include "sim/simulator.h"

#include <iostream>

// 框架提供构造与接口装配；主循环是乙本阶段的主要任务。
namespace bank {

BankSimulator::BankSimulator(Config cfg) : cfg_(cfg) {
    windows_.resize(static_cast<std::size_t>(cfg_.windowCount));
    for (int i = 0; i < cfg_.windowCount; ++i) {
        windows_[static_cast<std::size_t>(i)].id = i;
        windows_[static_cast<std::size_t>(i)].type =
            (i < cfg_.specialWindowCount) ? WindowType::Special
                                          : WindowType::General;
    }
    scheduler_ = &defaultScheduler_;
}

void BankSimulator::setCustomers(std::vector<Customer> customers) {
    customers_ = std::move(customers);
    // TODO(乙): 同时按 arriveTime 插入 customerIndex_，供查询使用
}

void BankSimulator::setScheduler(IScheduler* scheduler) {
    scheduler_ = scheduler ? scheduler : &defaultScheduler_;
}

void BankSimulator::setStateHook(std::function<void(const Customer&)> hook) {
    stateHook_ = std::move(hook);
}

void BankSimulator::run() {
    // TODO(乙): 逐分钟时间片主循环
    //  for (int minute = 0; minute < cfg_.openMinutes; ++minute) step(minute);
    //  之后继续处理已取号客户，直到「队列空且无在办客户」才结束。
    //  同刻事件固定顺序：先办结、后到达。
    //  每次客户状态变化调用 stateHook_，让丙的 Statistics 更新。
    std::cout << "TODO(乙): BankSimulator::run 尚未实现\n";
}

void BankSimulator::step(int minute) {
    (void)minute;
    // TODO(乙): 推进一分钟
}

int FifoScheduler::pickQueue(const CustomerQueue& general,
                             const CustomerQueue& special,
                             const std::vector<Window>& windows,
                             int now) {
    (void)windows;
    (void)now;
    if (general.empty() && special.empty()) return -1;
    if (general.empty()) return 1;
    if (special.empty()) return 0;
    // 本阶段 FCFS：比较两队队首到达时间
    return general.front().arriveTime <= special.front().arriveTime ? 0 : 1;
    // TODO(乙): 结合窗口空闲与「特殊窗口空闲可办一般业务」静态规则做叫号
}

} // namespace bank
