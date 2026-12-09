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

    bool validate() const {
        return windowCount > 0 && specialWindowCount >= 0
            && specialWindowCount <= windowCount
            && closeMinute > openMinute
            && limits.generalMax > 0 && limits.specialMax > 0
            && generalArrivalMean > 0 && specialArrivalMean > 0;
    }
    std::string summary() const {
        return "窗口=" + std::to_string(windowCount)
             + "(特殊" + std::to_string(specialWindowCount) + ")"
             + " 营业=" + std::to_string(openMinute) + "~" + std::to_string(closeMinute)
             + " seed=" + std::to_string(seed);
    }
};

} // namespace neu::bank::entity
