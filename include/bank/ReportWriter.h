// ReportWriter.h —— 报表输出（控制台 / 纯文本 / CSV）
//
// 只用 C++ 标准库：没有第三方依赖，也没有脚本语言参与，
// 因此同一份代码在 Windows(MinGW) 与 Linux(g++) 上行为一致。
#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "bank/Customer.h"
#include "bank/Result.h"
#include "bank/Statistics.h"

namespace bank {

class ReportWriter {
public:
    // ---- 控制台报表 ----
    static void printReport(const SimulationResult& result, const SimulationReport& report,
                            std::ostream& os);
    static void printWindowTable(const SimulationReport& report, std::ostream& os);
    static void printHourlyChart(const SimulationReport& report, std::ostream& os);
    static void printCustomerList(const std::vector<Customer>& customers, std::size_t limit,
                                  std::ostream& os);
    static void printEventLog(const std::vector<std::string>& log, std::size_t limit,
                              std::ostream& os);

    // ---- 文件导出 ----
    // 导出 4 个 CSV：customers / windows / hourly / summary，另有 report.txt
    static bool exportAll(const std::string& dir, const SimulationResult& result,
                          const SimulationReport& report, std::vector<std::string>& written,
                          std::string* error);

    // 单文件纯文本报表（便于直接放进实验报告）
    static bool exportText(const std::string& path, const SimulationResult& result,
                           const SimulationReport& report, std::string* error);
};

} // namespace bank
