#include "service/ConfigService.h"

#include <cstdlib>   // atoi
#include <fstream>
#include <iostream>

namespace neu {
namespace bank {
namespace service {

// 去掉字符串两头的空格和 \r（Windows 换行会留下 \r）
static std::string trim(const std::string& s) {
    int begin = 0;
    int end = (int)s.size() - 1;

    while (begin <= end) {
        char c = s[begin];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            begin = begin + 1;
        } else {
            break;
        }
    }
    while (end >= begin) {
        char c = s[end];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            end = end - 1;
        } else {
            break;
        }
    }

    if (begin > end) return "";
    return s.substr(begin, end - begin + 1);
}

entity::SimulationConfig ConfigService::defaults() const {
    entity::SimulationConfig cfg;
    // 这里的值就是 SimulationConfig 里的默认值，写出来是为了让人一眼看到
    cfg.windowCount = 4;
    cfg.specialWindowCount = 1;
    cfg.openMinute = 0;
    cfg.closeMinute = 480;
    cfg.generalArrivalMean = 4.0;
    cfg.specialArrivalMean = 12.0;
    cfg.seed = 20261209;
    cfg.serveUntilEmpty = true;
    return cfg;
}

// -----------------------------------------------------------------------------
// 读配置
//   每行形如 windowCount = 4
//   找到 '=' 切开，左边是键，右边是值。
//   认识的键就赋值，不认识的忽略（这样以后加字段不会读旧文件就报错）。
// -----------------------------------------------------------------------------
entity::SimulationConfig ConfigService::load(const std::string& path) {
    entity::SimulationConfig cfg = defaults();

    std::ifstream in(path.c_str());
    if (!in.is_open()) {
        std::cerr << "[提示] 配置文件打不开，使用默认配置：" << path << "\n";
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.size() == 0) continue;
        if (line[0] == '#') continue;

        int pos = (int)line.find('=');
        if (pos < 0) continue;

        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));

        if (key == "windowCount") {
            cfg.windowCount = atoi(value.c_str());
        } else if (key == "specialWindowCount") {
            cfg.specialWindowCount = atoi(value.c_str());
        } else if (key == "openMinute") {
            cfg.openMinute = atoi(value.c_str());
        } else if (key == "closeMinute") {
            cfg.closeMinute = atoi(value.c_str());
        } else if (key == "generalArrivalMean") {
            cfg.generalArrivalMean = atof(value.c_str());
        } else if (key == "specialArrivalMean") {
            cfg.specialArrivalMean = atof(value.c_str());
        } else if (key == "seed") {
            cfg.seed = (unsigned int)atoi(value.c_str());
        } else if (key == "serveUntilEmpty") {
            cfg.serveUntilEmpty = (value == "1" || value == "true");
        } else if (key == "generalMin") {
            cfg.limits.generalMin = atoi(value.c_str());
        } else if (key == "generalMax") {
            cfg.limits.generalMax = atoi(value.c_str());
        } else if (key == "specialMin") {
            cfg.limits.specialMin = atoi(value.c_str());
        } else if (key == "specialMax") {
            cfg.limits.specialMax = atoi(value.c_str());
        }
    }

    return cfg;
}

// -----------------------------------------------------------------------------
// 写配置：一项一行，下次 load 能原样读回来
// -----------------------------------------------------------------------------
bool ConfigService::save(const std::string& path, const entity::SimulationConfig& cfg) {
    std::ofstream out(path.c_str());
    if (!out.is_open()) {
        std::cerr << "[错误] 配置文件写不了：" << path << "\n";
        return false;
    }

    out << "# 银行排队仿真配置\n";
    out << "windowCount = " << cfg.windowCount << "\n";
    out << "specialWindowCount = " << cfg.specialWindowCount << "\n";
    out << "openMinute = " << cfg.openMinute << "\n";
    out << "closeMinute = " << cfg.closeMinute << "\n";
    out << "generalArrivalMean = " << cfg.generalArrivalMean << "\n";
    out << "specialArrivalMean = " << cfg.specialArrivalMean << "\n";
    out << "seed = " << cfg.seed << "\n";
    out << "serveUntilEmpty = " << (cfg.serveUntilEmpty ? 1 : 0) << "\n";
    out << "generalMin = " << cfg.limits.generalMin << "\n";
    out << "generalMax = " << cfg.limits.generalMax << "\n";
    out << "specialMin = " << cfg.limits.specialMin << "\n";
    out << "specialMax = " << cfg.limits.specialMax << "\n";

    return true;
}

// -----------------------------------------------------------------------------
// 校验：一条一条查，第一条不满足就返回，并把原因写给人看
// -----------------------------------------------------------------------------
bool ConfigService::validate(const entity::SimulationConfig& cfg, std::string* error) const {
    if (error != 0) *error = "";

    if (cfg.windowCount <= 0) {
        if (error != 0) *error = "窗口数必须大于 0";
        return false;
    }
    if (cfg.specialWindowCount < 0) {
        if (error != 0) *error = "特殊窗口数不能是负数";
        return false;
    }
    if (cfg.specialWindowCount > cfg.windowCount) {
        if (error != 0) *error = "特殊窗口数不能超过总窗口数";
        return false;
    }
    if (cfg.closeMinute <= cfg.openMinute) {
        if (error != 0) *error = "关门时间必须晚于开门时间";
        return false;
    }
    if (cfg.generalArrivalMean <= 0 || cfg.specialArrivalMean <= 0) {
        if (error != 0) *error = "平均到达间隔必须大于 0";
        return false;
    }
    if (cfg.limits.generalMax <= 0 || cfg.limits.specialMax <= 0) {
        if (error != 0) *error = "办理时长上限必须大于 0";
        return false;
    }
    if (cfg.limits.generalMin > cfg.limits.generalMax ||
        cfg.limits.specialMin > cfg.limits.specialMax) {
        if (error != 0) *error = "办理时长的下限不能大于上限";
        return false;
    }
    return true;
}

} // service
} // bank
} // neu