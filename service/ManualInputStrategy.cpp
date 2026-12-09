#include "service/ManualInputStrategy.h"

#include <iostream>
#include <string>

namespace neu::bank::service {

std::string ManualInputStrategy::describe() const { return "人工输入"; }

std::vector<entity::InputRecord> ManualInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;
    std::cout << "人工输入（到达分钟 业务类型 时长，空行结束）：\n";
    std::string line;
    int id = 0;
    while (std::getline(std::cin, line)) {
        if (line.empty()) break;
        try {
            std::stringstream ss(line);
            int t, d; std::string b;
            ss >> t >> b >> d;
            if (t < cfg.openMinute || t > cfg.closeMinute || d <= 0) continue;  // 非法数据校验
            entity::InputRecord rec;
            rec.id = ++id;
            rec.arriveTime = t;
            rec.type = entity::InputRecord::parseServiceType(b);
            rec.duration = d;
            rec.hasDuration = true;
            rec.duration = std::min(rec.duration, cfg.limits.maxFor(rec.type));
            out.push_back(rec);
        } catch (...) { /* TODO(甲)：非数字输入告警 */ }
    }
    return out;
}

} // namespace neu::bank::service
