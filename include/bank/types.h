// Types.h —— 公共基础类型：业务分类、时限配置、时钟换算
#pragma once

#include <cmath>
#include <string>

namespace bank {

// ---------------------------------------------------------------------------
// 业务类型
// ---------------------------------------------------------------------------
// 设计说明：用强类型枚举而非裸 int，避免“一般/特殊”在函数间传来传去时被
// 误传（例如把窗口类型当成业务类型）。同时便于后续扩展（如 VIP、对公）。
enum class ServiceType {
    General = 0, // 一般业务：单笔办理时间不超过 generalMax 分钟
    Special = 1  // 特殊业务：单笔办理时间不超过 specialMax 分钟
};

inline const char* typeName(ServiceType t) {
    return t == ServiceType::Special ? "特殊" : "一般";
}

inline const char* typeCode(ServiceType t) {
    return t == ServiceType::Special ? "S" : "G";
}

inline const char* typeFullName(ServiceType t) {
    return t == ServiceType::Special ? "特殊业务" : "一般业务";
}

// ---------------------------------------------------------------------------
// 业务办理时限
// ---------------------------------------------------------------------------
// 需求给定：一般业务 <= 5 分钟，特殊业务 <= 15 分钟。
// 但“下限”并非需求规定，仿真中若一律取上限会让结果失真，因此额外引入
// 下限，使服务时长在 [min, max] 上服从均匀分布（可持续调参做敏感性分析）。
struct ServiceLimits {
    double generalMin = 1.0;
    double generalMax = 5.0;
    double specialMin = 3.0;
    double specialMax = 15.0;

    double maxFor(ServiceType t) const {
        return t == ServiceType::Special ? specialMax : generalMax;
    }
    double minFor(ServiceType t) const {
        return t == ServiceType::Special ? specialMin : generalMin;
    }
};

// ---------------------------------------------------------------------------
// 时钟工具
// ---------------------------------------------------------------------------
// 内部统一使用“当日 0 点起的分钟数”作为时间单位（double），好处：
//   1) 加减运算即时间差，不必处理跨小时进位；
//   2) 与文件中的 "09:05:30" 可无损互转；
//   3) 统计量的量纲天然是“分钟”，无需额外换算。
struct Clock {
    // 540.0 -> "09:00:00"
    static std::string format(double minutes);
    // "09:00:00" -> "09:00"（用于报告表头）
    static std::string formatHM(double minutes);
    // 支持 "9:00" / "09:00:00" / "540" 三种写法；解析失败返回 -1
    static double parse(const std::string& text);

    static constexpr double kMinutesPerDay = 24.0 * 60.0;
};

} // namespace bank
