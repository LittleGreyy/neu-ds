// Result.h —— 仿真结果（引擎的输出、统计与报表的输入）
#pragma once

#include <string>
#include <vector>

#include "bank/Config.h"
#include "bank/Customer.h"
#include "bank/Types.h"

namespace bank {

// 窗口统计快照。
// 不直接把 Window 对象放进结果，是因为 Window 内部持有 Customer*，
// 脱离仿真上下文后指针语义含糊；快照是纯值类型，可安全拷贝、序列化。
struct WindowSnapshot {
    int id = 0;
    bool specialCapable = false;
    int servedGeneral = 0;
    int servedSpecial = 0;
    int borrowedForGeneral = 0; // 特殊窗口“跨界”办理一般业务的次数
    double busyMinutes = 0.0;
};

// 队列长度随时间变化的采样点（每次队长变动记一笔）
struct QueueSample {
    double time = 0.0;
    int generalSize = 0;
    int specialSize = 0;
};

struct SimulationResult {
    SimulationConfig config;

    std::vector<Customer> customers;          // 当日全部来客（含未办结）
    std::vector<WindowSnapshot> windows;      // 各窗口工作量
    std::vector<QueueSample> queueTimeline;   // 队长时序
    std::vector<std::string> eventLog;        // 叫号/到达/离开日志

    std::string inputDescription;             // 数据来源说明
    std::string inputFile;                    // 若来自文件，记录路径

    int peakGeneral = 0;                      // 一般业务队列峰值
    int peakSpecial = 0;                      // 特殊业务队列峰值
    double generalQueueArea = 0.0;            // 一般队列“队长×时间”积分
    double specialQueueArea = 0.0;            // 特殊队列积分
    double observationMinutes = 0.0;          // 统计观察时长

    int totalArrived = 0;
};

} // namespace bank
