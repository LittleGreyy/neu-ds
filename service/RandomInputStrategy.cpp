#include "service/RandomInputStrategy.h"

#include "common/Random.h"

namespace neu::bank::service {

std::string RandomInputStrategy::describe() const { return "随机输入"; }

std::vector<entity::InputRecord> RandomInputStrategy::prepareWithCount(
        const entity::SimulationConfig& cfg, int count) {
    std::vector<entity::InputRecord> out;
    common::Random rng(cfg.seed);
    int t = cfg.openMinute;
    for (int i = 0; i < count; ++i) {
        double gi = rng.exponential(cfg.generalArrivalMean);
        double si = rng.exponential(cfg.specialArrivalMean);
        t += static_cast<int>(gi + si) / 2 + 1;      // 双随机流合成到达间隔
        entity::InputRecord rec;
        rec.id = i + 1;
        rec.arriveTime = t;
        rec.type = (rng.uniform(0.0, 1.0) < 0.3) ? entity::ServiceType::Special
                                                  : entity::ServiceType::General;
        int lo = cfg.limits.minFor(rec.type), hi = cfg.limits.maxFor(rec.type);
        rec.duration = rng.uniformInt(lo, hi);
        rec.hasDuration = true;
        out.push_back(rec);
    }
    return out;
}

std::vector<entity::InputRecord> RandomInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    int span = cfg.closeMinute - cfg.openMinute;
    int n = static_cast<int>(span / ((cfg.generalArrivalMean + cfg.specialArrivalMean) / 2));
    return prepareWithCount(cfg, n > 0 ? n : 10);
}

std::vector<entity::InputRecord> InputSourceService::random(
        const entity::SimulationConfig& cfg, int count) {
    return RandomInputStrategy().prepareWithCount(cfg, count);
}

} // namespace neu::bank::service
