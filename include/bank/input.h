#pragma once

#include <string>
#include <vector>

#include "bank/types.h"

namespace bank {

enum class InputMode { Random, File, Manual };

// 课题要求 (2)：随机、文件、人工三种输入。
// 三种输入统一产出 std::vector<Customer>，交给 BankSimulator::setCustomers。
// TODO(甲)：实现生成 / 解析，并覆盖 docs/任务清单.md 第五节的非法输入清单。
class InputSource {
public:
    static std::vector<Customer> fromRandom(const Config& cfg, int count);
    static std::vector<Customer> fromFile(const std::string& path, const Config& cfg);
    static Customer fromManualLine(const std::string& line, const Config& cfg);
    static bool validate(const Customer& c, const Config& cfg, std::string* error);
};

} // namespace bank
