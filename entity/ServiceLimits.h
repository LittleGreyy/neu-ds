#pragma once
// 实体层 · 甲 · S1 输入与配置域（内嵌于 SimulationConfig）
#include "entity/Enums.h"

namespace neu::bank::entity {

struct ServiceLimits {
    int generalMin = 1;
    int generalMax = 5;      // 课题要求：一般业务 ≤ 5 分钟
    int specialMin = 1;
    int specialMax = 15;     // 课题要求：特殊业务 ≤ 15 分钟

    int maxFor(ServiceType t) const { return t == ServiceType::Special ? specialMax : generalMax; }
    int minFor(ServiceType t) const { return t == ServiceType::Special ? specialMin : generalMin; }
};

} // namespace neu::bank::entity
