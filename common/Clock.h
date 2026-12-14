#pragma once
// =============================================================================
// common/Clock.h
// 分钟数 ↔ "时:分" 字符串 的转换工具
// -----------------------------------------------------------------------------
// 【为什么要有它】
//   仿真里时间一律用「距 00:00 过了多少分钟」表示（int），
//   这样加减、比较都是整数运算，不用处理日期。
//   只有给人看的时候才转成 "10:05" 这种格式。
//
// 【例子】
//   605 分钟 = 10 小时 05 分 → formatHM(605) 返回 "10:05"
//   parse("10:05") 返回 605；格式不对返回 -1
// =============================================================================

#include <string>

namespace neu {
namespace bank {
namespace common {

class Clock {
public:
    // 一天有 1440 分钟。写成 static const，所有地方共用一份。
    static const int kMinutesPerDay = 1440;

    static std::string format(int minutes);      // 返回 "第 125 分钟"
    static std::string formatHM(int minutes);    // 返回 "02:05"（超过 24 小时会绕回）
    static int parse(const std::string& text);   // "10:05" → 605，失败返回 -1
};

} // common
} // bank
} // neu