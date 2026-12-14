#pragma once
// =============================================================================
// service/ManualInputStrategy.h —— 键盘手敲来客
// -----------------------------------------------------------------------------
// 演示的时候用：一行一个客户，格式
//     到达分钟 类型 办理时长
// 例：  5 general 4
// 直接回车（空行）或者输入 end 结束。
// =============================================================================

#include <string>
#include <vector>

#include "service/InputSourceService.h"

namespace neu {
namespace bank {
namespace service {

class ManualInputStrategy : public InputSourceService {
public:
    std::string describe() const;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg);
};

} // service
} // bank
} // neu