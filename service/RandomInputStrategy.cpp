#include "service/RandomInputStrategy.h"

#include "common/Random.h"

namespace neu::bank::service {

std::string RandomInputStrategy::describe() const { return "随机输入"; }

std::vector<entity::InputRecord> RandomInputStrategy::prepareWithCount(
        const entity::SimulationConfig& cfg, int count) {
    std::vector<entity::InputRecord> out;
    common::Random rng(cfg.seed);      // 同一个 seed 每次生成的数据都一样，方便复现
    int now = cfg.openMinute;

    for (int i = 0; i < count; ++i) {
        // 先决定业务类型：大约 30% 是特殊业务
        entity::ServiceType type = entity::ServiceType::General;
        if (rng.uniform(0.0, 1.0) < 0.3) type = entity::ServiceType::Special;

        // 到达间隔服从负指数分布，均值按业务类型取
        double mean = cfg.generalArrivalMean;
        if (type == entity::ServiceType::Special) mean = cfg.specialArrivalMean;
        int gap = static_cast<int>(rng.exponential(mean));
        if (gap < 1) gap = 1;              // 至少隔 1 分钟，避免同一分钟挤一堆
        now += gap;
        if (now > cfg.closeMinute) break; // 过了停止取号时间就不再生成

        entity::InputRecord rec;
        rec.id = static_cast<int>(out.size()) + 1;
        rec.arriveTime = now;
        rec.type = type;
        rec.duration = rng.uniformInt(cfg.limits.minFor(type), cfg.limits.maxFor(type));
        rec.hasDuration = true;
        out.push_back(rec);
    }
    return out;
}

std::vector<entity::InputRecord> RandomInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    // 按营业时长和平均到达间隔估一下大概来多少人
    int span = cfg.closeMinute - cfg.openMinute;
    double mean = (cfg.generalArrivalMean + cfg.specialArrivalMean) / 2.0;
    int count = 10;
    if (mean > 0) count = static_cast<int>(span / mean);
    if (count < 10) count = 10;
    return prepareWithCount(cfg, count);
}

std::vector<entity::InputRecord> InputSourceService::random(
        const entity::SimulationConfig& cfg, int count) {
    return RandomInputStrategy().prepareWithCount(cfg, count);
}

} // namespace neu::bank::service
