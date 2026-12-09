// Event.h —— 离散事件
#pragma once

#include "bank/Customer.h"
#include "bank/Types.h"

namespace bank {

enum class EventKind {
    Arrival = 0,  // 客户到店取号（进入排队区）
    Departure = 1 // 客户办理结束（离开窗口）
};

struct Event {
    double time = 0.0;   // 事件发生时刻（当日分钟数）
    long seq = 0;        // 同刻事件的入表序号，保证 FIFO 稳定
    EventKind kind = EventKind::Arrival;
    int customerId = 0;  // 关联客户主键
    ServiceType type = ServiceType::General;
};

// 有序链表的比较函数：先按时间升序，时间相同按入表序号升序（稳定）。
// 稳定性很关键：同一分钟“某人办理结束”与“某人到达”交错时，必须先释放窗口
// 再让新客户入队，否则会出现“窗口明明刚空却没人被叫号”的假排队。
struct EventLess {
    bool operator()(const Event& a, const Event& b) const {
        if (a.time != b.time) return a.time < b.time;
        return a.seq < b.seq;
    }
};

} // namespace bank
