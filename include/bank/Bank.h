// Bank.h —— 仿真引擎（离散事件驱动的核心）
//
// 设计要点：
//   1. 事件驱动：不按“每分钟推进”轮询，而是直接跳到下一个事件时刻，
//      无论仿真一天还是一个月，耗时都只与事件数成正比。
//   2. 事件表 = 有序链表，按键（时间, 入表序号）升序；取表头即“下一事件”。
//   3. 叫号 = 两条链式队列（一般 / 特殊），派号规则见 dispatch()。
#pragma once

#include <deque>
#include <string>
#include <vector>

#include "bank/Config.h"
#include "bank/Customer.h"
#include "bank/Event.h"
#include "bank/InputRecord.h"
#include "bank/LinkedQueue.h"
#include "bank/Random.h"
#include "bank/Result.h"
#include "bank/SortedList.h"
#include "bank/Window.h"

namespace bank {

class Bank {
public:
    explicit Bank(const SimulationConfig& cfg);

    // 装载来客记录（三种输入方式的统一入口）
    void loadRecords(std::vector<InputRecord> records, const std::string& description,
                     const std::string& sourceFile = std::string());

    // 执行一次完整仿真
    SimulationResult run();

    // 供调试/演示：当前时刻
    double now() const { return currentTime_; }

private:
    void scheduleArrivals();
    void integrateQueues(double until);
    void handleArrival(const Event& e);
    void handleDeparture(const Event& e);
    void dispatch();
    void assignTo(Window& w, Customer* c);
    double drawDuration(ServiceType type);
    void recordQueueSample();
    void log(const std::string& line);

    SimulationConfig cfg_;
    Random rng_;

    std::deque<Customer> customers_;      // 稳定地址的客户存储（队列里存指针）
    std::vector<Customer*> byId_;         // id -> 客户
    std::vector<Window> windows_;

    SortedList<Event> eventList_;         // 有序链表：事件表
    LinkedQueue<Customer*> generalQueue_; // 链式队列：一般业务叫号队列
    LinkedQueue<Customer*> specialQueue_; // 链式队列：特殊业务叫号队列

    std::vector<InputRecord> records_;
    std::string description_;
    std::string sourceFile_;

    double currentTime_ = 0.0;
    double lastIntegrate_ = 0.0;
    double generalQueueArea_ = 0.0;
    double specialQueueArea_ = 0.0;
    int peakGeneral_ = 0;
    int peakSpecial_ = 0;
    long seq_ = 0;
    int nextId_ = 0;
    int generalIssued_ = 0;
    int specialIssued_ = 0;

    std::vector<QueueSample> timeline_;
    std::vector<std::string> log_;
    static const std::size_t kMaxLogLines = 20000;
};

} // namespace bank
