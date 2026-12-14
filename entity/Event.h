#pragma once
// =============================================================================
// entity/Event.h —— 实体层 · 一条事件（对应表 event）
// -----------------------------------------------------------------------------
// 仿真过程中发生的三件事都记成事件：
//   Arrive   客户到达
//   Dispatch 客户被叫到窗口
//   Depart   客户办完离开
// 事件日志的用途是「事后复盘」：看某个人几点来、等了几分钟、几点走。
//
// 【排序规则】
//   事件表要按时间排。同一分钟可能有多件事，此时按 seq（发生序号）排，
//   这样同一分钟内谁先谁后是确定的，不会因为排序算法不稳定而变来变去。
// =============================================================================

#include "entity/Enums.h"

namespace neu {
namespace bank {
namespace entity {

struct Event {
    int id = 0;                       // 数据库主键
    int runId = 0;                    // 归属的仿真批次
    int time = 0;                     // 第几分钟发生
    int seq = 0;                      // 全局发生序号（同一个时刻里比大小）
    EventKind kind = EventKind::Arrive;
    int customerId = 0;               // 涉及的客户 id
    ServiceType type = ServiceType::General;

    // 排序规则：先比时间，时间相同再比序号。
    // SortedList<Event> 靠这个函数把事件排好。
    bool operator<(const Event& other) const {
        if (time != other.time) return time < other.time;
        return seq < other.seq;
    }
};

// 单独再给一个比较器类，老代码 / 自检里用的是 EventLess 这个名字，保留。
struct EventLess {
    bool operator()(const Event& a, const Event& b) const {
        return a < b;
    }
};

} // entity
} // bank
} // neu