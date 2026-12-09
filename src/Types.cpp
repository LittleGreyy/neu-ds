// Types.cpp —— 时钟换算实现
//
// 内部时间统一用“当日 0 点起的分钟数”表示；对外展示时再转成 HH:MM:SS。
#include "bank/Types.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <vector>

namespace bank {
namespace {

std::string trimCopy(const std::string& s) {
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

} // namespace

std::string Clock::format(double minutes) {
    if (minutes < 0 || !std::isfinite(minutes)) return "--:--:--";
    double m = std::fmod(minutes, kMinutesPerDay);
    if (m < 0) m += kMinutesPerDay;
    int totalSec = static_cast<int>(m * 60.0 + 0.5); // 四舍五入到秒
    int h = totalSec / 3600;
    int mi = (totalSec % 3600) / 60;
    int s = totalSec % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", h, mi, s);
    return std::string(buf);
}

std::string Clock::formatHM(double minutes) {
    if (minutes < 0 || !std::isfinite(minutes)) return "--:--";
    return format(minutes).substr(0, 5);
}

double Clock::parse(const std::string& text) {
    std::string t = trimCopy(text);
    if (t.empty()) return -1.0;

    // 纯数字：直接当作分钟数
    bool numeric = true;
    for (char c : t) {
        if (!std::isdigit(static_cast<unsigned char>(c)) && c != '.' && c != '-') {
            numeric = false;
            break;
        }
    }
    if (numeric) {
        double v = std::atof(t.c_str());
        return v < 0 ? -1.0 : v;
    }

    // HH:MM 或 HH:MM:SS
    std::vector<int> parts;
    std::stringstream ss(t);
    std::string seg;
    while (std::getline(ss, seg, ':')) {
        parts.push_back(std::atoi(trimCopy(seg).c_str()));
    }
    if (parts.size() < 2 || parts.size() > 3) return -1.0;

    int h = parts[0];
    int m = parts[1];
    int s = parts.size() > 2 ? parts[2] : 0;
    if (h < 0 || h > 24 || m < 0 || m > 59 || s < 0 || s > 59) return -1.0;
    if (h == 24 && (m != 0 || s != 0)) return -1.0;
    return h * 60.0 + m + s / 60.0;
}

} // namespace bank
