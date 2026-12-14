#pragma once
// =============================================================================
// entity/Window.h —— 实体层 · 一个服务窗口（对应表 `window`）
// -----------------------------------------------------------------------------
// 窗口同一时刻只能服务一个人，所以要记「当前在给谁办、从第几分钟开始办、
// 要办多久」。到点了仿真器会调 release() 把它清空，再去队列里叫下一个。
//
// 几个计数器是给报表用的：
//   servedGeneral      这个窗口办了几个普通客户
//   servedSpecial      办了几个特殊客户
//   borrowedForGeneral 特殊窗口「跨界」办了几个普通客户（R3 规则）
//   busyMinutes        一共忙了多少分钟（算利用率用）
// =============================================================================

#include "entity/Enums.h"

namespace neu {
namespace bank {
namespace entity {

struct Window {
    int id = 0;
    int runId = 0;
    WindowType type = WindowType::General;
    bool specialCapable = false;     // 能不能办特殊业务

    int current = -1;                // 当前客户在 customers 数组里的下标，-1 表示空闲
    int startTime = -1;              // 本次办理的开始时刻
    int plannedDuration = 0;         // 本次要办多久

    int busyMinutes = 0;
    int servedGeneral = 0;
    int servedSpecial = 0;
    int borrowedForGeneral = 0;

    // 能不能办这种业务：特殊业务只有特殊窗口能办，普通业务谁都能办
    bool canServe(ServiceType t) const {
        if (t == ServiceType::Special) return specialCapable;
        return true;
    }

    bool idle() const {
        return current < 0;
    }

    // 开始办理：记下是谁、几点开始、要办多久
    void assign(int customerIndex, int now, int duration) {
        current = customerIndex;
        startTime = now;
        plannedDuration = duration;
    }

    // 办理结束：累加忙碌时间，清空窗口
    void release(int minutes) {
        busyMinutes = busyMinutes + minutes;
        current = -1;
        startTime = -1;
        plannedDuration = 0;
    }
};

} // entity
} // bank
} // neu