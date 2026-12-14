#pragma once
// =============================================================================
// service/ConfigService.h —— 配置文件的读写与校验
// -----------------------------------------------------------------------------
// 配置文件是「key = value」的纯文本，一行一项，例如：
//   windowCount = 4
//   closeMinute = 480
// 用这种格式而不是 JSON/XML，是因为解析起来只要 find('=') 一行代码，
// 大一水平完全能讲清楚。
// =============================================================================

#include <string>

#include "entity/SimulationConfig.h"

namespace neu {
namespace bank {
namespace service {

class ConfigService {
public:
    // 从文件读配置。文件打不开时返回一份默认配置（不崩）。
    entity::SimulationConfig load(const std::string& path);

    // 写配置。成功返回 true。
    bool save(const std::string& path, const entity::SimulationConfig& cfg);

    // 校验配置。不合法时把原因写进 *error（传 0 表示不关心原因）。
    bool validate(const entity::SimulationConfig& cfg, std::string* error) const;

    // 一份能直接跑的默认配置
    entity::SimulationConfig defaults() const;
};

} // service
} // bank
} // neu