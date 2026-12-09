#include "service/FileInputStrategy.h"

#include <fstream>
#include <sstream>

namespace neu::bank::service {

std::string FileInputStrategy::describe() const { return "文件输入"; }

std::vector<entity::InputRecord> FileInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;
    std::ifstream in("data/customers_sample.csv");
    std::string line;
    int id = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::stringstream ss(line);
        std::string a, b, c;
        if (!std::getline(ss, a, ',') || !std::getline(ss, b, ',')) continue;
        std::getline(ss, c, ',');
        try {
            entity::InputRecord rec;
            rec.id = ++id;
            rec.arriveTime = std::stoi(a);
            rec.type = entity::InputRecord::parseServiceType(b);
            if (!c.empty()) { rec.duration = std::stoi(c); rec.hasDuration = true; }
            int lo = cfg.limits.minFor(rec.type), hi = cfg.limits.maxFor(rec.type);
            if (rec.duration < lo || rec.duration > hi) rec.duration = hi;  // 超限截断
            if (rec.arriveTime < cfg.openMinute || rec.arriveTime > cfg.closeMinute) continue;
            out.push_back(rec);
        } catch (...) { /* 非法行告警并跳过 TODO(甲) */ }
    }
    return out;
}

} // namespace neu::bank::service
