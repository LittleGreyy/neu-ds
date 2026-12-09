#pragma once
// 业务层 · 乙 · S2 仿真与派号域（核心算法 / 事务处理类）
// 事件驱动主循环 + 派号三规则；到产出 SimulationResult 为止，不查库、不统计、不修正。
#include <vector>
#include "common/Random.h"
#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"
#include "entity/SimulationResult.h"

namespace neu::bank::service {

class BankService {
public:
    explicit BankService(entity::SimulationConfig cfg);

    void loadRecords(std::vector<entity::InputRecord> records);
    entity::SimulationResult run();

    const entity::SimulationConfig& config() const { return cfg_; }
    const std::vector<entity::InputRecord>& records() const { return records_; }

private:
    void scheduleArrivals();
    void integrateQueues(int now, int generalSize, int specialSize);
    void recordQueueSample(int now, int generalSize, int specialSize);

    entity::SimulationConfig cfg_;
    std::vector<entity::InputRecord> records_;
    common::Random rng_;
    entity::SimulationResult result_;
};

} // namespace neu::bank::service
