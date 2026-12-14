#pragma once
// 实体层 · 甲 · S1 输入与配置域（对应表 simulation_config）
// 只有字段与纯值校验，禁止 SQL / 业务编排 / 控制台输出
#include <cstdint>
#include <string>
#include "entity/ServiceLimits.h"

namespace neu::bank::entity {

struct SimulationConfig {
    int id = 0;
    int windowCount = 4;
    int specialWindowCount = 1;
    int openMinute = 0;
    int closeMinute = 480;                 // 营业 8 小时
    ServiceLimits limits{};
    double generalArrivalMean = 4.0;       // 到达间隔均值（分钟）
    double specialArrivalMean = 12.0;
    std::uint32_t seed = 20261209;
    bool serveUntilEmpty = true;           // 停止取号后已取号客户办完

    // 只做纯值校验，不查数据库、不打印
    bool validate() const {
        if (windowCount <= 0) return false;                       // 至少要有一个窗口
        if (specialWindowCount < 0) return false;
        if (specialWindowCount > windowCount) return false;       // 特殊窗口不能比窗口总数还多
        if (openMinute < 0) return false;
        if (closeMinute <= openMinute) return false;              // 营业结束要晚于开始
        if (limits.generalMin < 0) return false;
        if (limits.generalMax <= 0) return false;
        if (limits.generalMin > limits.generalMax) return false;  // 下限不能大于上限
        if (limits.specialMin < 0) return false;
        if (limits.specialMax <= 0) return false;
        if (limits.specialMin > limits.specialMax) return false;
        if (generalArrivalMean <= 0) return false;                // 到达间隔均值必须为正
        if (specialArrivalMean <= 0) return false;
        return true;
    }
    std::string summary() const {
        return "窗口=" + std::to_string(windowCount)
             + "(特殊" + std::to_string(specialWindowCount) + ")"
             + " 营业=" + std::to_string(openMinute) + "~" + std::to_string(closeMinute)
             + " seed=" + std::to_string(seed);
    }
};

} // namespace neu::bank::entity
