#pragma once
// 实体层 · 乙（窗口快照，随 simulation_result 一并落库）
namespace neu::bank::entity {
struct WindowSnapshot {
    int id = 0;
    bool specialCapable = false;
    int servedGeneral = 0;
    int servedSpecial = 0;
    int borrowedForGeneral = 0;
    int busyMinutes = 0;
};
} // namespace neu::bank::entity
