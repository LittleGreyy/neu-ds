#include "service/ConfigService.h"

#include <fstream>

namespace neu::bank::service {

entity::SimulationConfig ConfigService::defaults() const {
    return entity::SimulationConfig{};
}

entity::SimulationConfig ConfigService::load(const std::string& path) {
    // TODO(甲)：解析 key=value 配置文件并做容错（缺字段用默认值）
    entity::SimulationConfig cfg = defaults();
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        auto p = line.find('=');
        if (p == std::string::npos) continue;
        std::string k = line.substr(0, p), v = line.substr(p + 1);
        try {
            if (k == "windowCount") cfg.windowCount = std::stoi(v);
            else if (k == "specialWindowCount") cfg.specialWindowCount = std::stoi(v);
            else if (k == "closeMinute") cfg.closeMinute = std::stoi(v);
            else if (k == "seed") cfg.seed = static_cast<std::uint32_t>(std::stoul(v));
        } catch (...) { /* 非法行告警并跳过 */ }
    }
    return cfg;
}

bool ConfigService::save(const std::string& path, const entity::SimulationConfig& cfg) {
    std::ofstream out(path);
    if (!out) return false;
    out << "windowCount=" << cfg.windowCount << "\n"
        << "specialWindowCount=" << cfg.specialWindowCount << "\n"
        << "openMinute=" << cfg.openMinute << "\n"
        << "closeMinute=" << cfg.closeMinute << "\n"
        << "seed=" << cfg.seed << "\n";
    return true;
}

bool ConfigService::validate(const entity::SimulationConfig& cfg, std::string* error) const {
    if (!cfg.validate()) {
        if (error) *error = "窗口数/营业时长/业务时限/到达均值不合法";
        return false;
    }
    return true;
}

} // namespace neu::bank::service
