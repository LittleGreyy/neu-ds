// InputSource.h —— 输入源抽象与三种实现（策略模式）
//
// 需求(2)：可以随机、文件及人工输入数据。
// 面向接口编程：客户端只依赖 InputSource，新增输入方式（数据库、网络）时
// 只需增加一个子类，符合开闭原则。
#pragma once

#include <string>
#include <vector>

#include "bank/Config.h"
#include "bank/InputRecord.h"

namespace bank {

class InputSource {
public:
    virtual ~InputSource() = default;

    // 输入方式的一行描述，写入报表以说明数据来源
    virtual std::string describe() const = 0;

    // 生成来客记录。成功返回 true；失败时 error 写入原因。
    // warnings 收集可容忍的问题（如时长超限已截断）。
    virtual bool prepare(const SimulationConfig& cfg,
                         std::vector<InputRecord>& out,
                         std::vector<std::string>& warnings,
                         std::string* error) = 0;
};

// ---- 1) 随机输入：泊松到达 ----
class RandomInput : public InputSource {
public:
    std::string describe() const override { return "随机生成（泊松到达 + 均匀服务时长）"; }
    bool prepare(const SimulationConfig& cfg,
                 std::vector<InputRecord>& out,
                 std::vector<std::string>& warnings,
                 std::string* error) override;
};

// ---- 2) 文件输入：CSV/空白分隔 ----
class FileInput : public InputSource {
public:
    explicit FileInput(std::string path) : path_(std::move(path)) {}
    std::string describe() const override { return "文件读入：" + path_; }
    bool prepare(const SimulationConfig& cfg,
                 std::vector<InputRecord>& out,
                 std::vector<std::string>& warnings,
                 std::string* error) override;

    // 直接解析文件（供查询模式与测试复用）
    static bool parseFile(const std::string& path,
                          std::vector<InputRecord>& out,
                          std::vector<std::string>& warnings,
                          std::string* error);

private:
    std::string path_;
};

// ---- 3) 人工输入：由交互界面逐条录入 ----
class ManualInput : public InputSource {
public:
    explicit ManualInput(std::vector<InputRecord> records) : records_(std::move(records)) {}
    std::string describe() const override { return "人工录入：" + std::to_string(records_.size()) + " 条"; }
    bool prepare(const SimulationConfig& cfg,
                 std::vector<InputRecord>& out,
                 std::vector<std::string>& warnings,
                 std::string* error) override;

private:
    std::vector<InputRecord> records_;
};

} // namespace bank
