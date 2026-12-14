#pragma once
// =============================================================================
// service/RandomInputStrategy.h —— 随机生成来客
// -----------------------------------------------------------------------------
// 思路：把「一般客户」和「特殊客户」看成两条独立的到达流，
//      每条都是泊松到达（间隔服从指数分布）。
//      两条流合并之后，间隔的平均值是 1/(1/meanG + 1/meanS)，
//      每次到达属于哪一类，按两条流的「强度」比例抽签决定。
//
// 这样写的好处：
//   1) 只用一次循环就能生成，不用维护两个时间指针再排序；
//   2) 数学上是严格的「两个泊松过程的叠加」，答辩讲得清。
// =============================================================================

#include <string>
#include <vector>

#include "service/InputSourceService.h"

namespace neu {
namespace bank {
namespace service {

class RandomInputStrategy : public InputSourceService {
public:
    std::string describe() const;

    // 按配置生成，人数不固定（一直到关门为止）
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg);

    // 指定生成多少个客户（敏感性分析用，保证每轮人一样多，才可比）
    std::vector<entity::InputRecord> prepareWithCount(const entity::SimulationConfig& cfg,
                                                      int count);
};

} // service
} // bank
} // neu