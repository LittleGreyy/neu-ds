#pragma once
// 实体层 · 乙 · S2 仿真与派号域（对应表 window）
#include "entity/Enums.h"

namespace neu::bank::entity {

struct Window {
    int id = 0;
    int runId = 0;
    WindowType type = WindowType::General;
    bool specialCapable = false;
    int current = -1;                        // 当前办理的客户 id
    int startTime = -1;
    int plannedDuration = 0;
    int busyMinutes = 0;
    int servedGeneral = 0;
    int servedSpecial = 0;
    int borrowedForGeneral = 0;              // 特殊窗口跨界办一般业务次数

    bool canServe(ServiceType t) const {
        if (t == ServiceType::Special) return specialCapable;
        return true;
    }
    bool idle() const { return current < 0; }
    void assign(int customerId, int now, int duration) {
        current = customerId; startTime = now; plannedDuration = duration;
    }
    void release(int minutes) {
        busyMinutes += minutes; current = -1; startTime = -1; plannedDuration = 0;
    }
};

} // namespace neu::bank::entity
