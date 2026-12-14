#include "common/Clock.h"

#include <cstdio>    // sprintf, snprintf
#include <cstdlib>   // atoi

namespace neu {
namespace bank {
namespace common {

// "第 125 分钟"
std::string Clock::format(int minutes) {
    char buf[32];
    sprintf(buf, "第 %d 分钟", minutes);
    return std::string(buf);
}

// -----------------------------------------------------------------------------
// "10:05" 格式。
//   小时 = minutes / 60，分钟 = minutes % 60，
//   小时再 % 24，这样 1500 分钟（第二天 01:00）显示成 "01:00"。
// %02d 的意思是「至少两位，不够前面补 0」。
// -----------------------------------------------------------------------------
std::string Clock::formatHM(int minutes) {
    if (minutes < 0) minutes = 0;
    int h = (minutes / 60) % 24;
    int m = minutes % 60;

    char buf[16];
    snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
    return std::string(buf);
}

// -----------------------------------------------------------------------------
// 把 "10:05" 解析成 605。
// 步骤：先找冒号的位置，冒号前是小时、冒号后是分钟，
//       再检查范围（小时 0~23，分钟 0~59），不合法返回 -1。
// -----------------------------------------------------------------------------
int Clock::parse(const std::string& text) {
    int pos = (int)text.find(':');
    if (pos < 0) return -1;

    std::string hourText = text.substr(0, pos);
    std::string minuteText = text.substr(pos + 1);

    int h = atoi(hourText.c_str());
    int m = atoi(minuteText.c_str());

    if (h < 0 || h > 23) return -1;
    if (m < 0 || m > 59) return -1;
    return h * 60 + m;
}

} // common
} // bank
} // neu