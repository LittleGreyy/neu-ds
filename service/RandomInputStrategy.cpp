#include "service/RandomInputStrategy.h"

#include "common/Random.h"

namespace neu {
namespace bank {
namespace service {

std::string RandomInputStrategy::describe() const {
    return "随机生成（泊松到达）";
}

// 不指定人数：一直生成到关门
std::vector<entity::InputRecord> RandomInputStrategy::prepare(const entity::SimulationConfig& cfg) {
    return prepareWithCount(cfg, -1);
}

// -----------------------------------------------------------------------------
// 核心：按「两个泊松过程叠加」生成到达记录
//
//   一般客户到达强度 rateG = 1 / 平均间隔
//   特殊客户到达强度 rateS = 1 / 平均间隔
//   合并后强度 total = rateG + rateS，所以下一个到达的平均间隔是 1/total
//   这个人是普通还是特殊，按 rateG : rateS 的比例抽签
//
// count <= 0 表示不限人数，一直到关门为止。
// -----------------------------------------------------------------------------
std::vector<entity::InputRecord> RandomInputStrategy::prepareWithCount(
        const entity::SimulationConfig& cfg, int count) {
    std::vector<entity::InputRecord> out;

    common::Random rng(cfg.seed);

    double rateG = 1.0 / cfg.generalArrivalMean;
    double rateS = 1.0 / cfg.specialArrivalMean;
    double totalRate = rateG + rateS;
    double shareG = rateG / totalRate;      // 抽到普通客户的概率

    double t = (double)cfg.openMinute;      // 当前时刻，用小数算更准
    int made = 0;

    while (true) {
        if (count > 0 && made >= count) break;
        if (made >= 20000) break;           // 防止参数写错（均值填 0.001）时死循环

        double gap = rng.exponential(1.0 / totalRate);
        t = t + gap;

        if (t >= (double)cfg.closeMinute) break;   // 关门以后不再来人

        entity::InputRecord rec;
        rec.arriveTime = (int)t;

        double dice = rng.uniform(0.0, 1.0);
        if (dice < shareG) {
            rec.type = entity::ServiceType::General;
        } else {
            rec.type = entity::ServiceType::Special;
        }

        // 办理时长在上下限之间均匀抽一个整数
        rec.duration = rng.uniformInt(cfg.limits.minFor(rec.type),
                                      cfg.limits.maxFor(rec.type));
        rec.hasDuration = true;

        out.push_back(rec);
        made = made + 1;
    }

    // 到达时间本身就是递增的（每步加一个正数），不用再排序。
    // 只补上序号，方便日志里对照。
    for (int i = 0; i < (int)out.size(); i++) {
        out[i].id = i + 1;
        out[i].runId = 0;
    }
    return out;
}

// 静态入口：敏感性分析每轮调它
std::vector<entity::InputRecord> InputSourceService::random(
        const entity::SimulationConfig& cfg, int count) {
    RandomInputStrategy strategy;
    return strategy.prepareWithCount(cfg, count);
}

} // service
} // bank
} // neu