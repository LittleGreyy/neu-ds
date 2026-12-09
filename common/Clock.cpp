#include "common/Clock.h"

#include <cstdio>
#include <cstdlib>

namespace neu::bank::common {

std::string Clock::format(int minutes) {
    return "第 " + std::to_string(minutes) + " 分钟";
}

std::string Clock::formatHM(int minutes) {
    if (minutes < 0) minutes = 0;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", (minutes / 60) % 24, minutes % 60);
    return std::string(buf);
}

int Clock::parse(const std::string& text) {
    auto pos = text.find(':');
    if (pos == std::string::npos) return -1;
    int h = std::atoi(text.substr(0, pos).c_str());
    int m = std::atoi(text.substr(pos + 1).c_str());
    if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
    return h * 60 + m;
}

} // namespace neu::bank::common
