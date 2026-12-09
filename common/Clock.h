#pragma once
// 甲 · S1 输入与配置域 / common 横切
// 分钟 ↔ 时刻字符串（营业时间从 0 分钟起算）
#include <string>

namespace neu::bank::common {

class Clock {
public:
    static constexpr int kMinutesPerDay = 1440;

    static std::string format(int minutes);      // "第 125 分钟"
    static std::string formatHM(int minutes);    // "10:05"
    static int parse(const std::string& text);   // "10:05" → 605，失败返回 -1
};

} // namespace neu::bank::common
