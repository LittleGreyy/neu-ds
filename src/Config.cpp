#include "bank/Config.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace bank {
namespace {

std::string trim(const std::string& s) {
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // namespace

// ---------------------------------------------------------------------------
// SimulationConfig
// ---------------------------------------------------------------------------
std::string SimulationConfig::validate() const {
    if (windowCount <= 0) return "窗口总数必须为正整数";
    if (specialWindowCount < 0) return "特殊窗口数不能为负";
    if (specialWindowCount > windowCount) return "特殊窗口数不能超过窗口总数";
    if (openMinute < 0 || closeMinute > Clock::kMinutesPerDay) return "营业时间超出 00:00-24:00";
    if (closeMinute <= openMinute) return "停止营业时刻必须晚于开始营业时刻";
    if (limits.generalMax <= 0 || limits.specialMax <= 0) return "业务办理时限必须为正";
    if (limits.generalMin < 0 || limits.specialMin < 0) return "业务办理时长下限不能为负";
    if (limits.generalMin > limits.generalMax) return "一般业务时长下限大于上限";
    if (limits.specialMin > limits.specialMax) return "特殊业务时长下限大于上限";
    if (generalArrivalMean <= 0 || specialArrivalMean <= 0) return "到达间隔均值必须为正";
    return "";
}

std::string SimulationConfig::summary() const {
    std::ostringstream os;
    os << "窗口 " << windowCount << " 个（其中特殊窗口 " << specialWindowCount << " 个）"
       << " | 营业 " << Clock::formatHM(openMinute) << "-" << Clock::formatHM(closeMinute)
       << " | 一般业务 " << limits.generalMin << "~" << limits.generalMax << " 分钟"
       << " | 特殊业务 " << limits.specialMin << "~" << limits.specialMax << " 分钟"
       << " | 到达间隔均值 一般 " << generalArrivalMean << " 分钟 / 特殊 "
       << specialArrivalMean << " 分钟";
    return os.str();
}

// ---------------------------------------------------------------------------
// 配置文件
// ---------------------------------------------------------------------------
bool loadConfigFromFile(const std::string& path, SimulationConfig& cfg, std::string* error) {
    std::ifstream in(path.c_str());
    if (!in) {
        if (error) *error = "无法打开配置文件: " + path;
        return false;
    }

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        std::string s = trim(line);
        if (s.empty() || s[0] == '#') continue;

        std::size_t eq = s.find('=');
        if (eq == std::string::npos) {
            if (error) {
                *error = "第 " + std::to_string(lineNo) + " 行缺少 '='";
            }
            return false;
        }
        std::string key = lower(trim(s.substr(0, eq)));
        std::string val = trim(s.substr(eq + 1));
        // 允许行尾注释
        std::size_t hash = val.find('#');
        if (hash != std::string::npos) val = trim(val.substr(0, hash));

        if (key == "windows" || key == "window_count") {
            cfg.windowCount = std::atoi(val.c_str());
        } else if (key == "special_windows" || key == "special_window_count") {
            cfg.specialWindowCount = std::atoi(val.c_str());
        } else if (key == "open") {
            double v = Clock::parse(val);
            if (v >= 0) cfg.openMinute = v;
        } else if (key == "close") {
            double v = Clock::parse(val);
            if (v >= 0) cfg.closeMinute = v;
        } else if (key == "general_min") {
            cfg.limits.generalMin = std::atof(val.c_str());
        } else if (key == "general_max") {
            cfg.limits.generalMax = std::atof(val.c_str());
        } else if (key == "special_min") {
            cfg.limits.specialMin = std::atof(val.c_str());
        } else if (key == "special_max") {
            cfg.limits.specialMax = std::atof(val.c_str());
        } else if (key == "general_mean") {
            cfg.generalArrivalMean = std::atof(val.c_str());
        } else if (key == "special_mean") {
            cfg.specialArrivalMean = std::atof(val.c_str());
        } else if (key == "seed") {
            cfg.seed = static_cast<unsigned>(std::atoi(val.c_str()));
        } else if (key == "serve_until_empty") {
            cfg.serveUntilEmpty = (val != "0" && lower(val) != "false");
        } else {
            // 未知键不算错误，只提示，便于配置文件向前兼容
            if (error) *error += "忽略未知配置项: " + key + "\n";
        }
    }

    std::string err = cfg.validate();
    if (!err.empty()) {
        if (error) *error = err;
        return false;
    }
    return true;
}

bool saveConfigToFile(const std::string& path, const SimulationConfig& cfg, std::string* error) {
    std::ofstream out(path.c_str());
    if (!out) {
        if (error) *error = "无法写入配置文件: " + path;
        return false;
    }
    out << "# 银行客户业务模拟 —— 参数配置\n";
    out << "windows = " << cfg.windowCount << "\n";
    out << "special_windows = " << cfg.specialWindowCount << "\n";
    out << "open = " << Clock::formatHM(cfg.openMinute) << "\n";
    out << "close = " << Clock::formatHM(cfg.closeMinute) << "\n";
    out << "general_min = " << cfg.limits.generalMin << "\n";
    out << "general_max = " << cfg.limits.generalMax << "\n";
    out << "special_min = " << cfg.limits.specialMin << "\n";
    out << "special_max = " << cfg.limits.specialMax << "\n";
    out << "general_mean = " << cfg.generalArrivalMean << "\n";
    out << "special_mean = " << cfg.specialArrivalMean << "\n";
    out << "seed = " << cfg.seed << "\n";
    out << "serve_until_empty = " << (cfg.serveUntilEmpty ? 1 : 0) << "\n";
    return true;
}

} // namespace bank
