#pragma once
// 实体层 · 乙 · S2 仿真与派号域（对应表 customer）
#include "entity/Enums.h"

namespace neu::bank::entity {

struct Customer {
    int id = 0;                       // 主键
    int runId = 0;
    int ticket = 0;                   // 取号
    ServiceType type = ServiceType::General;
    int arriveTime = 0;
    int startTime = -1;
    int endTime = -1;
    int windowId = -1;
    int plannedDuration = 0;
    CustomerState state = CustomerState::Waiting;
    bool isDeleted = false;           // 逻辑删除

    bool served() const { return state == CustomerState::Done; }
    int waitTime() const { return startTime >= 0 ? startTime - arriveTime : -1; }
    // 逗留时间 = 离开 - 到达（含等待 + 办理），统计口径只能用这个
    int dwellTime() const { return endTime >= 0 ? endTime - arriveTime : -1; }
};

} // namespace neu::bank::entity
