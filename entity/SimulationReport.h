#pragma once
// =============================================================================
// entity/SimulationReport.h —— 实体层 · 仿真统计报表（对应表 simulation_report）
// -----------------------------------------------------------------------------
// 这是「一次仿真的人话版总结」，也是丙这块的核心交付物。
// 它把 SimulationResult 里散落的流水，算成经理一眼能看懂的几个数：
//   来了多少人、办完多少、平均等多久、最长排到几个人、窗口累不累、
//   几点人最多。
//
// 【它不是 SimulationResult 的复制品】
//   Result 记的是「每一条流水」，Report 记的是「算出来的指标」。
//   之所以分开，是因为报表要落库、要打印、要做敏感性对比，
//   而 Result 只在内存里活一次，量很大、结构也不同。
//
// 【四块字段】
//   1) 时间窗：几点开门、几点关门、实际算了多久、最后一个人几点走
//   2) 计数：到达/办结/没办完，两个峰值
//   3) 队列与资源：平均排队人数、窗口利用率
//   4) 嵌套统计：三类客户各一个 TypeStat，外加按小时分的客流桶
// =============================================================================

#include <vector>

#include "entity/HourBucket.h"
#include "entity/TypeStat.h"

namespace neu {
namespace bank {
namespace entity {

struct SimulationReport {
    // --- 一、标识与时间窗 -----------------------------------------------------
    int id = 0;                     // 主键，0 表示还没落库
    int runId = 0;                  // 归属的仿真批次号（所有表靠它串起来）
    int openMinute = 0;             // 开门时刻（分钟）
    int closeMinute = 0;            // 关门时刻 = 开门 + 实际观测分钟数
    int observationMinutes = 0;     // 实际观测了多少分钟（算平均队列长度的分母）
    int lastLeaveTime = 0;          // 最后一个客户离开的时刻

    // --- 二、人数 -------------------------------------------------------------
    int totalArrived = 0;           // 一共来了多少人
    int totalServed = 0;            // 办完了多少人
    int totalUnserved = 0;          // 没办完多少人（关门时还在排队/正在办）
    int peakGeneral = 0;            // 普通队列最长排到几个人
    int peakSpecial = 0;            // 特殊队列最长排到几个人

    // --- 三、队列与资源 -------------------------------------------------------
    // 平均排队人数 = 队列面积 / 观测分钟数（时间加权，不是简单平均）
    double avgQueueGeneral = 0.0;
    double avgQueueSpecial = 0.0;

    // 窗口利用率 = 所有窗口忙碌分钟之和 / (窗口数 × 观测分钟数)，夹在 [0,1]
    double windowUtilization = 0.0;

    // --- 四、嵌套统计 ---------------------------------------------------------
    // 这三个不存进 simulation_report 表，而是拆到 type_stat 表的三行里
    // （category 列分别写 general / special / all）。
    TypeStat general;
    TypeStat special;
    TypeStat all;

    // 分时客流：每个到达小时一个桶，按小时升序放好
    std::vector<HourBucket> hourly;
};

} // entity
} // bank
} // neu