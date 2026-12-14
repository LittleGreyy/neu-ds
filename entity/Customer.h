#pragma once
// =============================================================================
// entity/Customer.h —— 实体层 · 一个客户（对应表 customer）
// -----------------------------------------------------------------------------
// 客户从进门到离开，所有时刻和状态都记在这里：
//   arriveTime  第几分钟到的
//   startTime   第几分钟被叫到窗口（-1 表示还没叫到）
//   endTime     第几分钟办完（-1 表示还没办完）
//   windowId    在几号窗口办的（-1 表示还没分配）
//
// 【两个时间口径，千万别混】
//   waitTime()  等待时间 = 开始办理 - 到达      （只算排队）
//   dwellTime() 逗留时间 = 办理结束 - 到达      （排队 + 办理）
//   统计报表里的「平均等待」用前者，「平均逗留」用后者，利特尔法则用前者。
//
// 【为什么要 isDeleted】
//   人工修正里「删除一条记录」是逻辑删除：行还留着（报表要能追溯这个人来过），
//   只是查询时过滤掉。所以加一个标记，而不是真的 DELETE。
// =============================================================================

#include "entity/Enums.h"

namespace neu {
namespace bank {
namespace entity {

struct Customer {
    int id = 0;                          // 数据库主键
    int runId = 0;                       // 归属的仿真批次
    int ticket = 0;                      // 排队票号（对外展示用这个）
    ServiceType type = ServiceType::General;
    int arriveTime = 0;
    int startTime = -1;
    int endTime = -1;
    int windowId = -1;
    int plannedDuration = 0;             // 计划办理时长（分钟）
    CustomerState state = CustomerState::Waiting;
    bool isDeleted = false;              // 逻辑删除标记

    // 是否已经办完
    bool served() const {
        return state == CustomerState::Done;
    }

    // 等待时间（分钟）。没被叫到窗口时 startTime 还是 -1，返回 -1 表示「无意义」。
    int waitTime() const {
        if (startTime < 0) return -1;
        return startTime - arriveTime;
    }

    // 逗留时间（分钟）= 离开 - 到达。没办完时 endTime 是 -1，返回 -1。
    int dwellTime() const {
        if (endTime < 0) return -1;
        return endTime - arriveTime;
    }
};

} // entity
} // bank
} // neu