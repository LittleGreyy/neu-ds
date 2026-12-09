#pragma once
// 实体层 · 乙 · S2 仿真与派号域（对应表 event）
// EventLess：时间升序 + 序号稳定的比较器（事件表用 SortedList 承载）
#include "entity/Enums.h"

namespace neu::bank::entity {

struct Event {
    int id = 0;
    int runId = 0;
    int time = 0;
    int seq = 0;
    EventKind kind = EventKind::Arrive;
    int customerId = 0;
    ServiceType type = ServiceType::General;
};

struct EventLess {
    bool operator()(const Event& a, const Event& b) const {
        if (a.time != b.time) return a.time < b.time;
        return a.seq < b.seq;                 // 同刻事件按序号稳定排序
    }
};

} // namespace neu::bank::entity
