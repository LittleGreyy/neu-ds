#pragma once
// =============================================================================
// service/FileInputStrategy.h —— 从 CSV 文件读来客
// -----------------------------------------------------------------------------
// 文件长这样（# 开头是注释，空行忽略）：
//   到达分钟,类型,办理时长
//   3,general,4
//   5,special,9
//   8,general          ← 只写两列也行，办理时长到时候随机抽
//
// 为什么要支持「不写时长」：真实数据里往往只能统计到「几点来了个人」，
// 办多久是事后才知道的，仿真时就得自己抽。
// =============================================================================

#include <string>
#include <vector>

#include "service/InputSourceService.h"

namespace neu {
namespace bank {
namespace service {

class FileInputStrategy : public InputSourceService {
public:
    explicit FileInputStrategy(const std::string& path);

    std::string describe() const;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg);

private:
    std::string path_;
};

} // service
} // bank
} // neu