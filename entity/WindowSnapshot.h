#pragma once
// =============================================================================
// entity/WindowSnapshot.h —— 实体层 · 仿真结束时的窗口快照
// -----------------------------------------------------------------------------
// 仿真跑完后，每个窗口把自己这一天干了多少活报上来：
// 办了几个普通/特殊客户、跨了几次界、总共忙了多少分钟。
// 它随 simulation_result 一起保存，不单独建表，所以字段比 Window 少。
// =============================================================================

namespace neu {
namespace bank {
namespace entity {

struct WindowSnapshot {
    int id = 0;
    bool specialCapable = false;
    int servedGeneral = 0;
    int servedSpecial = 0;
    int borrowedForGeneral = 0;
    int busyMinutes = 0;
};

} // entity
} // bank
} // neu