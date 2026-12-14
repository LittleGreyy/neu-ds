#pragma once
// 业务层 · 甲 · S1 输入与配置域（文件输入（CSV 解析 + 容错））
#include <string>
#include <vector>
#include "service/InputSourceService.h"

namespace neu::bank::service {

class FileInputStrategy : public InputSourceService {
public:
    // 默认读 data/customers_sample.csv；写测试或者换数据文件时可以传别的路径
    explicit FileInputStrategy(std::string path = "data/customers_sample.csv");

    std::string describe() const override;
    std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) override;

private:
    std::string path_;
};

} // namespace neu::bank::service
