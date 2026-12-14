#pragma once
// =============================================================================
// service/StatisticsService.h —— 把仿真结果算成报表
// -----------------------------------------------------------------------------
// 【它的边界】
//   只做「算」：算平均等待、算标准差、算分时客流、算利用率。
//   不连数据库、不打印、不知道 Dao 存在 —— 所以它没有构造函数参数。
//   这样它既能在正式流程里用，也能在自检里单独拿一个空结果来算。
//
// 【两个 buildReport 的区别】
//   buildReport(result)         不知道营业几点开始，按 0 点算（适合自检）
//   buildReport(result, cfg)    从配置里取 openMinute（正式流程用这个，
//                               否则 8 点开门的银行，分时桶会整体错位）
// =============================================================================

#include "entity/SimulationConfig.h"
#include "entity/SimulationReport.h"
#include "entity/SimulationResult.h"

namespace neu {
namespace bank {
namespace service {

class StatisticsService {
public:
    entity::SimulationReport buildReport(const entity::SimulationResult& result);
    entity::SimulationReport buildReport(const entity::SimulationResult& result,
                                         const entity::SimulationConfig& cfg);

    // 利特尔法则校验：L ≈ λ × W
    //   L = 平均排队人数，λ = 每分钟办结人数，W = 平均等待时间
    // 相对误差小于 kLittleLawTolerance 就算吻合。
    bool checkLittleLaw(const entity::SimulationReport& report) const;

    // 允许的相对误差 15%。样本小的时候波动本来就大，卡太严会天天报警。
    static const double kLittleLawTolerance;

private:
    // 真正的计算入口
    entity::SimulationReport build(const entity::SimulationResult& result, int openMinute);
};

} // service
} // bank
} // neu