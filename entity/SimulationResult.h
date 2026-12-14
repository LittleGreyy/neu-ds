#pragma once
// =============================================================================
// entity/SimulationResult.h —— 实体层 · 一次仿真的完整结果（对应表 simulation_result）
// -----------------------------------------------------------------------------
// 仿真器跑完把「发生了什么」全装在这里，四个 vector 分别装：
//   customers     每个客户的流水（到达/开始/结束/在几号窗口）
//   windows       每个窗口的统计快照
//   queueTimeline 每分钟的队长采样
//   eventLog      事件日志（到达/派号/离开）
//
// 【注意】它只描述「发生了什么」，不算平均数、不算利用率、不落库。
//   算指标是 StatisticsService（丙）的事，落库是 Dao 的事。
//   这条边界就是四层架构里「结果对象 ≠ 报表对象」的由来。
// =============================================================================

#include <string>
#include <vector>

#include "entity/Customer.h"
#include "entity/Event.h"
#include "entity/QueueSample.h"
#include "entity/SimulationConfig.h"
#include "entity/WindowSnapshot.h"

namespace neu {
namespace bank {
namespace entity {

struct SimulationResult {
    int id = 0;                          // 就是 runId（自增主键）
    int configId = 0;                    // 用的是哪份配置
    std::string inputDescription;        // 输入来源的一句话说明
    std::string inputFile;               // 从文件读的话记文件名

    int peakGeneral = 0;                 // 普通队列最长排到几个人
    int peakSpecial = 0;                 // 特殊队列最长排到几个人

    double generalQueueArea = 0.0;       // 普通队列「人数 × 分钟」的累加（面积）
    double specialQueueArea = 0.0;       // 特殊队列面积

    int observationMinutes = 0;          // 实际观测了多少分钟
    int totalArrived = 0;                // 一共来了多少人

    std::vector<Customer> customers;
    std::vector<WindowSnapshot> windows;
    std::vector<QueueSample> queueTimeline;
    std::vector<Event> eventLog;
};

} // entity
} // bank
} // neu