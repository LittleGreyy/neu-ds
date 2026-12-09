#pragma once
// 业务层 · 甲 · S1 输入与配置域（文件输入（CSV 解析 + 容错））
#include <string>
#include <vector>
#include "service/InputSourceService.h"

namespace neu::bank::service {

class FileInputStrategy : public InputSourceService {
public:
    std::string describe() const override;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) override;
};

} // namespace neu::bank::service
