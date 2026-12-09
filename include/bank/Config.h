// Config.h —— 仿真参数与配置文件读写
#pragma once

#include <string>

#include "bank/Types.h"

namespace bank {

struct SimulationConfig {
    // ---- 窗口 ----
    int windowCount = 4;         // 窗口总数 N
    int specialWindowCount = 1;  // 其中可办理特殊业务的窗口数

    // ---- 营业时间（当日分钟数）----
    double openMinute = 9 * 60;   // 09:00 开始营业
    double closeMinute = 17 * 60; // 17:00 停止取号

    // ---- 业务时限 ----
    ServiceLimits limits;

    // ---- 到达强度：平均每隔多少分钟来一位 ----
    double generalArrivalMean = 3.0;
    double specialArrivalMean = 12.0;

    // ---- 其他 ----
    unsigned seed = 2026;
    bool serveUntilEmpty = true; // 停止取号后是否把在场客户办完

    // 参数合法性检查：返回空串表示合法，否则返回错误原因。
    std::string validate() const;

    // 一行式参数摘要，用于报表抬头。
    std::string summary() const;
};

// 配置文件读写。格式为 key = value，一行一项，# 开头为注释。
// 返回 true 表示成功；失败时 error 写入原因（可为 nullptr）。
bool loadConfigFromFile(const std::string& path, SimulationConfig& cfg, std::string* error);
bool saveConfigToFile(const std::string& path, const SimulationConfig& cfg, std::string* error);

} // namespace bank
