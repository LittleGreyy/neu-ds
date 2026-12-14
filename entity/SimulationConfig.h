#pragma once
// =============================================================================
// entity/SimulationConfig.h —— 实体层 · 一次仿真的配置（对应表 simulation_config）
// -----------------------------------------------------------------------------
// 这个结构体回答「这次仿真怎么跑」：
//   开几个窗口、几个是特殊窗口、几点开门几点关门、
//   一般/特殊客户平均多久来一个、随机种子是多少。
//
// 它只有字段和两个简单的判断函数，不连数据库、不打印、不跑仿真 ——
// 那些是 dao 和 service 的事。这就是四层架构里「实体层最干净」的意思。
// =============================================================================

#include <string>
#include <cstdio>

#include "entity/ServiceLimits.h"

namespace neu {
namespace bank {
namespace entity {

struct SimulationConfig {
    int id = 0;                     // 数据库主键，0 表示还没入过库
    int windowCount = 4;            // 一共几个窗口
    int specialWindowCount = 1;     // 其中几个是特殊业务窗口
    int openMinute = 0;             // 开门时刻（距 00:00 的分钟数）
    int closeMinute = 480;          // 关门时刻（480 = 8 小时营业）
    ServiceLimits limits;           // 办理时长上下限

    double generalArrivalMean = 4.0;    // 一般客户平均每 4 分钟来一个
    double specialArrivalMean = 12.0;   // 特殊客户平均每 12 分钟来一个

    unsigned int seed = 20261209;   // 随机种子（同一个种子 = 同样的来客）
    bool serveUntilEmpty = true;    // 停止取号后，已取号的客户是否办完再关门

    // -------------------------------------------------------------------------
    // 检查配置是否合理。返回 false 说明有参数写错了，不该拿去跑仿真。
    // 检查项：至少 1 个窗口、特殊窗口不超过总窗口、关门晚于开门、
    //         时长上限为正、到达均值大于 0（否则指数分布会除零）。
    // -------------------------------------------------------------------------
    bool validate() const {
        if (windowCount <= 0) return false;
        if (specialWindowCount < 0) return false;
        if (specialWindowCount > windowCount) return false;
        if (closeMinute <= openMinute) return false;
        if (limits.generalMax <= 0) return false;
        if (limits.specialMax <= 0) return false;
        if (generalArrivalMean <= 0) return false;
        if (specialArrivalMean <= 0) return false;
        return true;
    }

    // 一行文字摘要，打印配置时用。
    // sprintf 是 C 的写法，比在 C++ 里拼一堆加号更直观。
    std::string summary() const {
        char buf[256];
        sprintf(buf, "窗口=%d(特殊%d) 营业=%d~%d seed=%u",
                windowCount, specialWindowCount, openMinute, closeMinute, seed);
        return std::string(buf);
    }
};

} // entity
} // bank
} // neu