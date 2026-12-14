#include "service/ConfigService.h"

#include <fstream>
#include <string>

#include "common/Clock.h"
#include "common/TextUtil.h"

namespace neu::bank::service {

namespace {

// 去掉 # 后面的注释，配置文件里就可以写说明了
std::string stripComment(const std::string& line) {
    std::string::size_type pos = line.find('#');
    if (pos == std::string::npos) return line;
    return line.substr(0, pos);
}

// 营业时间可能写成 480，也可能写成 "10:05"，统一换成分钟数，失败返回 -1
int toMinute(const std::string& text) {
    if (text.find(':') != std::string::npos) return common::Clock::parse(text);
    int minute = -1;
    if (common::parseInt(text, minute)) return minute;
    return -1;
}

// 1 / true / yes / on 当成打开，0 / false / no / off 当成关闭
bool toBool(const std::string& text, bool& result) {
    std::string s = text;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = static_cast<char>(s[i] - 'A' + 'a');
    }
    if (s == "1" || s == "true" || s == "yes" || s == "on") { result = true; return true; }
    if (s == "0" || s == "false" || s == "no" || s == "off") { result = false; return true; }
    return false;
}

} // namespace

entity::SimulationConfig ConfigService::defaults() const {
    return entity::SimulationConfig{};
}

entity::SimulationConfig ConfigService::load(const std::string& path) {
    // 先整份用默认值，读到哪一项就覆盖哪一项，缺的项保留默认值
    entity::SimulationConfig cfg = defaults();
    std::ifstream in(path);
    if (!in.is_open()) {
        return cfg;   // 文件不存在或者打不开，就当作全部用默认值
    }

    std::string line;
    int number = 0;
    double decimal = 0.0;
    bool flag = false;

    while (std::getline(in, line)) {
        // 先去掉注释，再去掉首尾空格
        std::string text = common::trim(stripComment(line));
        if (text.empty()) continue;                      // 空行、纯注释行

        std::string::size_type pos = text.find('=');
        if (pos == std::string::npos) continue;          // 没有等号，不是配置行

        std::string key = common::trim(text.substr(0, pos));
        std::string value = common::trim(text.substr(pos + 1));
        if (value.empty()) continue;                     // 等号后面没写值，保留默认值

        if (key == "windowCount") {
            if (common::parseInt(value, number) && number > 0) cfg.windowCount = number;
        } else if (key == "specialWindowCount") {
            if (common::parseInt(value, number) && number >= 0) cfg.specialWindowCount = number;
        } else if (key == "openMinute") {
            int minute = toMinute(value);
            if (minute >= 0) cfg.openMinute = minute;
        } else if (key == "closeMinute") {
            int minute = toMinute(value);
            if (minute >= 0) cfg.closeMinute = minute;
        } else if (key == "generalMin") {
            if (common::parseInt(value, number) && number >= 0) cfg.limits.generalMin = number;
        } else if (key == "generalMax") {
            if (common::parseInt(value, number) && number > 0) cfg.limits.generalMax = number;
        } else if (key == "specialMin") {
            if (common::parseInt(value, number) && number >= 0) cfg.limits.specialMin = number;
        } else if (key == "specialMax") {
            if (common::parseInt(value, number) && number > 0) cfg.limits.specialMax = number;
        } else if (key == "generalArrivalMean") {
            if (common::parseDouble(value, decimal) && decimal > 0) cfg.generalArrivalMean = decimal;
        } else if (key == "specialArrivalMean") {
            if (common::parseDouble(value, decimal) && decimal > 0) cfg.specialArrivalMean = decimal;
        } else if (key == "seed") {
            if (common::parseInt(value, number) && number > 0) {
                cfg.seed = static_cast<std::uint32_t>(number);
            }
        } else if (key == "serveUntilEmpty") {
            if (toBool(value, flag)) cfg.serveUntilEmpty = flag;
        }
        // 其它不认识的 key 直接跳过，保证旧配置文件也能正常读
    }
    return cfg;
}

bool ConfigService::save(const std::string& path, const entity::SimulationConfig& cfg) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "# bank-sim 参数配置（key=value，# 后面的内容是注释）\n"
        << "windowCount=" << cfg.windowCount << "\n"
        << "specialWindowCount=" << cfg.specialWindowCount << "\n"
        << "openMinute=" << cfg.openMinute << "\n"
        << "closeMinute=" << cfg.closeMinute << "\n"
        << "generalMin=" << cfg.limits.generalMin << "\n"
        << "generalMax=" << cfg.limits.generalMax << "\n"
        << "specialMin=" << cfg.limits.specialMin << "\n"
        << "specialMax=" << cfg.limits.specialMax << "\n"
        << "generalArrivalMean=" << cfg.generalArrivalMean << "\n"
        << "specialArrivalMean=" << cfg.specialArrivalMean << "\n"
        << "seed=" << cfg.seed << "\n"
        << "serveUntilEmpty=" << (cfg.serveUntilEmpty ? 1 : 0) << "\n";
    return true;
}

bool ConfigService::validate(const entity::SimulationConfig& cfg, std::string* error) const {
    // 分开判断，是为了能告诉用户具体哪一项不对
    if (cfg.windowCount <= 0) {
        if (error) *error = "窗口数必须大于 0";
        return false;
    }
    if (cfg.specialWindowCount < 0 || cfg.specialWindowCount > cfg.windowCount) {
        if (error) *error = "特殊窗口数要在 0 到窗口数之间";
        return false;
    }
    if (cfg.openMinute < 0 || cfg.closeMinute <= cfg.openMinute) {
        if (error) *error = "营业结束时间必须晚于开始时间";
        return false;
    }
    if (cfg.limits.generalMin < 0 || cfg.limits.generalMax <= 0
            || cfg.limits.generalMin > cfg.limits.generalMax) {
        if (error) *error = "一般业务时长上下限不合法";
        return false;
    }
    if (cfg.limits.specialMin < 0 || cfg.limits.specialMax <= 0
            || cfg.limits.specialMin > cfg.limits.specialMax) {
        if (error) *error = "特殊业务时长上下限不合法";
        return false;
    }
    if (cfg.generalArrivalMean <= 0 || cfg.specialArrivalMean <= 0) {
        if (error) *error = "到达间隔均值必须大于 0";
        return false;
    }
    return cfg.validate();
}

} // namespace neu::bank::service
