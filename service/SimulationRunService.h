#pragma once
// =============================================================================
// service/SimulationRunService.h —— 跑一次仿真并落库
// -----------------------------------------------------------------------------
// 它是「仿真」和「数据库」之间的一根线：
//   BankService 只负责算，算完把结果交出来；
//   本类负责把结果拆开，写进 simulation_result / input_record / customer /
//   event / queue_sample / window 这几张表。
//
// 为什么要单独一个类：
//   如果让 BankService 自己存库，它就离不开数据库了 ——
//   以后想「只算不存」做对比实验就做不到。分开之后两边都能单独用。
// =============================================================================

#include <vector>

#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"

namespace neu {
namespace bank {
namespace service {

class SimulationRunService {
public:
    // 返回本次仿真的 runId（>0）。写库失败时返回 0。
    int runAndPersist(const entity::SimulationConfig& cfg,
                      const std::vector<entity::InputRecord>& records);
};

} // service
} // bank
} // neu