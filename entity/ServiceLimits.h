#pragma once
// =============================================================================
// entity/ServiceLimits.h —— 实体层 · 办理时长上下限
// -----------------------------------------------------------------------------
// 课题要求：一般业务不超过 5 分钟，特殊业务不超过 15 分钟。
// 这个结构体就是把这四条边界集中放好，仿真里随机抽时长时夹一下：
//   抽出来 3 分钟，一般业务范围 1~5，合法，就用 3；
//   抽出来 40 分钟，超过 15，就夹成 15。
// 它被嵌在 SimulationConfig 里，不单独建表，所以没有 id。
// =============================================================================

#include "entity/Enums.h"

namespace neu {
namespace bank {
namespace entity {

struct ServiceLimits {
    int generalMin = 1;     // 一般业务最短办理分钟数
    int generalMax = 5;     // 一般业务最长（课题要求 ≤ 5）
    int specialMin = 1;     // 特殊业务最短
    int specialMax = 15;    // 特殊业务最长（课题要求 ≤ 15）

    // 按业务类型取上限 / 下限，省得调用方自己写 if
    int maxFor(ServiceType t) const {
        if (t == ServiceType::Special) return specialMax;
        return generalMax;
    }

    int minFor(ServiceType t) const {
        if (t == ServiceType::Special) return specialMin;
        return generalMin;
    }
};

} // entity
} // bank
} // neu