#pragma once
// 业务层 · 甲 · S1 输入与配置域（策略接口）
// 三种输入统一产出 std::vector<InputRecord>，交给 BankService::loadRecords()。
#include <string>
#include <vector>
#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"

namespace neu::bank::service {

class InputSourceService {
public:
    virtual ~InputSourceService() = default;
    virtual std::string describe() const = 0;
    virtual std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) = 0;

    // 静态便捷入口（由 RandomInputStrategy 实现），供 main / 演示直接调用
    static std::vector<entity::InputRecord> random(const entity::SimulationConfig& cfg, int count);
};

} // namespace neu::bank::service
