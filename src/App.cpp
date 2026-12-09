#include "bank/App.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#include "bank/Bank.h"
#include "bank/ReportWriter.h"
#include "bank/Statistics.h"

namespace bank {
namespace {

// ---- 安全读取：遇到 EOF 返回 false，由上层统一退出 ----
bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    std::cout.flush();
    if (!std::getline(std::cin, out)) return false;
    while (!out.empty() && (out.back() == '\r' || out.back() == '\n')) out.pop_back();
    return true;
}

bool readInt(const std::string& prompt, int& value) {
    while (true) {
        std::string s;
        if (!readLine(prompt, s)) return false;
        if (s.empty()) return true; // 空输入表示保持原值
        char* end = nullptr;
        long v = std::strtol(s.c_str(), &end, 10);
        if (end != s.c_str() && *end == '\0') {
            value = static_cast<int>(v);
            return true;
        }
        std::cout << "  [!] 请输入整数\n";
    }
}

bool readDouble(const std::string& prompt, double& value) {
    while (true) {
        std::string s;
        if (!readLine(prompt, s)) return false;
        if (s.empty()) return true;
        char* end = nullptr;
        double v = std::strtod(s.c_str(), &end);
        if (end != s.c_str() && *end == '\0') {
            value = v;
            return true;
        }
        std::cout << "  [!] 请输入数字\n";
    }
}

std::string fmt(double v, int prec = 2) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(prec) << v;
    return os.str();
}

} // namespace

// ---------------------------------------------------------------------------
int App::run(int argc, char** argv) {
    // ---- 命令行参数（便于脚本化与批量实验）----
    std::string cliMode;
    std::string cliFile;
    std::string cliConfig;
    bool autoExport = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](std::string& dst) {
            if (i + 1 < argc) dst = argv[++i];
        };
        if (a == "--config") {
            next(cliConfig);
        } else if (a == "--file") {
            cliMode = "file";
            next(cliFile);
        } else if (a == "--random") {
            cliMode = "random";
        } else if (a == "--out") {
            next(outDir_);
            autoExport = true;
        } else if (a == "--windows") {
            std::string v;
            next(v);
            if (!v.empty()) cfg_.windowCount = std::atoi(v.c_str());
        } else if (a == "--special") {
            std::string v;
            next(v);
            if (!v.empty()) cfg_.specialWindowCount = std::atoi(v.c_str());
        } else if (a == "--seed") {
            std::string v;
            next(v);
            if (!v.empty()) cfg_.seed = static_cast<unsigned>(std::atoi(v.c_str()));
        } else if (a == "--general-mean") {
            std::string v;
            next(v);
            if (!v.empty()) cfg_.generalArrivalMean = std::atof(v.c_str());
        } else if (a == "--special-mean") {
            std::string v;
            next(v);
            if (!v.empty()) cfg_.specialArrivalMean = std::atof(v.c_str());
        } else if (a == "--open") {
            std::string v;
            next(v);
            double t = Clock::parse(v);
            if (t >= 0) cfg_.openMinute = t;
        } else if (a == "--close") {
            std::string v;
            next(v);
            double t = Clock::parse(v);
            if (t >= 0) cfg_.closeMinute = t;
        } else if (a == "--compare") {
            cliMode = "compare";
        } else if (a == "--help" || a == "-h") {
            cliMode = "help";
        }
    }

    if (!cliConfig.empty()) {
        std::string err;
        if (!loadConfigFromFile(cliConfig, cfg_, &err)) {
            std::cout << "[错误] 配置文件读取失败：" << err << "\n";
            return 2;
        }
    }

    if (cliMode == "help") {
        std::cout << "用法: bank_sim [选项]\n"
                     "  --random              随机数据直接仿真\n"
                     "  --file <路径>         从文件读入数据仿真\n"
                     "  --config <路径>       载入参数配置\n"
                     "  --out <目录>          导出 csv/txt 报表\n"
                     "  --windows N           窗口总数\n"
                     "  --special M           特殊窗口数\n"
                     "  --seed S              随机种子\n"
                     "  --general-mean X      一般业务平均到达间隔（分钟）\n"
                     "  --special-mean Y      特殊业务平均到达间隔（分钟）\n"
                     "  --open / --close      营业时间，如 9:00 / 17:00\n"
                     "  --compare             窗口数量敏感性对比\n"
                     "  不带参数进入交互菜单\n";
        return 0;
    }

    if (!cliMode.empty()) {
        bool ok = false;
        if (cliMode == "random") {
            ok = doRandomRun();
        } else if (cliMode == "file") {
            ok = doFileRun(cliFile);
        } else if (cliMode == "compare") {
            compareMenu();
            return 0;
        }
        if (ok && autoExport) exportMenu();
        return ok ? 0 : 1;
    }

    interactiveLoop();
    return 0;
}

// ---------------------------------------------------------------------------
void App::printHeader() const {
    std::cout << "\n";
    std::cout << "============================================================\n";
    std::cout << "            银行客户业务模拟系统  Bank Queue Simulator\n";
    std::cout << "============================================================\n";
    std::cout << " 窗口 " << cfg_.windowCount << " 个（特殊 " << cfg_.specialWindowCount
              << " 个） | 营业 " << Clock::formatHM(cfg_.openMinute) << "-"
              << Clock::formatHM(cfg_.closeMinute) << " | 一般业务 <= " << cfg_.limits.generalMax
              << " 分钟 | 特殊业务 <= " << cfg_.limits.specialMax << " 分钟\n";
    std::cout << " 数据状态：" << (history_.hasData() ? "已载入一次仿真结果" : "暂无数据")
              << "   输出目录：" << outDir_ << "\n";
    std::cout << "------------------------------------------------------------\n";
    std::cout << "  1. 随机生成数据并仿真\n";
    std::cout << "  2. 从文件读入数据并仿真\n";
    std::cout << "  3. 人工录入数据并仿真\n";
    std::cout << "  4. 查看/刷新统计报表\n";
    std::cout << "  5. 查询数据\n";
    std::cout << "  6. 修改仿真参数\n";
    std::cout << "  7. 修正/更新数据记录\n";
    std::cout << "  8. 导出报表(CSV + TXT)\n";
    std::cout << "  9. 窗口数量敏感性对比\n";
    std::cout << "  0. 退出\n";
    std::cout << "------------------------------------------------------------\n";
}

void App::interactiveLoop() {
    while (true) {
        printHeader();
        std::string s;
        if (!readLine("请选择 [0-9]: ", s)) return;
        if (s == "0" || s == "q" || s == "Q") return;
        if (s == "1") {
            doRandomRun();
        } else if (s == "2") {
            std::string path;
            if (!readLine("请输入数据文件路径: ", path)) return;
            if (!path.empty()) doFileRun(path);
        } else if (s == "3") {
            doManualRun();
        } else if (s == "4") {
            showLastReport();
        } else if (s == "5") {
            queryMenu();
        } else if (s == "6") {
            configMenu();
        } else if (s == "7") {
            updateMenu();
        } else if (s == "8") {
            exportMenu();
        } else if (s == "9") {
            compareMenu();
        } else {
            std::cout << "  [!] 无效选项\n";
        }
    }
}

// ---------------------------------------------------------------------------
bool App::doRandomRun() {
    std::string err = cfg_.validate();
    if (!err.empty()) {
        std::cout << "[错误] 参数非法：" << err << "\n";
        return false;
    }
    return simulate(std::unique_ptr<InputSource>(new RandomInput()), "");
}

bool App::doFileRun(const std::string& path) {
    return simulate(std::unique_ptr<InputSource>(new FileInput(path)), path);
}

bool App::doManualRun() {
    std::vector<InputRecord> records;
    std::cout << "\n【人工录入】每行一位客户：到达时刻 类别[G/S] [办理分钟数]\n";
    std::cout << "示例：09:05 G    或  09:12 S 10.5     输入 end 结束录入\n";
    while (true) {
        std::string line;
        if (!readLine("> ", line)) return false;
        if (line == "end" || line == "END") break;
        if (line.empty()) continue;

        std::istringstream ss(line);
        std::string t, ty;
        ss >> t >> ty;
        double arrive = Clock::parse(t);
        if (arrive < 0) {
            std::cout << "  [!] 时间格式应为 HH:MM 或 HH:MM:SS\n";
            continue;
        }
        bool ok = true;
        ServiceType type = parseServiceType(ty, &ok);
        if (!ok) {
            std::cout << "  [!] 类别应为 G 或 S\n";
            continue;
        }
        InputRecord r;
        r.arriveTime = arrive;
        r.type = type;
        double dur = 0;
        if (ss >> dur) {
            r.hasDuration = true;
            r.duration = dur;
        }
        records.push_back(r);
    }
    if (records.empty()) {
        std::cout << "  [!] 没有录入任何客户\n";
        return false;
    }
    return simulate(std::unique_ptr<InputSource>(new ManualInput(records)), "");
}

// ---------------------------------------------------------------------------
bool App::simulate(std::unique_ptr<InputSource> source, const std::string& sourceFile) {
    std::vector<InputRecord> records;
    std::vector<std::string> warnings;
    std::string error;

    if (!source->prepare(cfg_, records, warnings, &error)) {
        std::cout << "[错误] " << error << "\n";
        return false;
    }
    for (const std::string& w : warnings) {
        std::cout << "  [提示] " << w << "\n";
    }

    Bank bank(cfg_);
    bank.loadRecords(records, source->describe(), sourceFile);
    SimulationResult result = bank.run();

    if (result.customers.empty()) {
        std::cout << "[错误] 没有任何客户进入系统，请检查输入数据\n";
        return false;
    }

    history_.setResult(std::move(result));
    SimulationReport report = buildReport(history_.result());
    ReportWriter::printReport(history_.result(), report, std::cout);
    std::cout << "  [完成] 已生成 " << history_.result().customers.size()
              << " 条客户记录，可用菜单 5/8 查询与导出。\n";
    return true;
}

void App::showLastReport() {
    if (!history_.hasData()) {
        std::cout << "  [!] 暂无数据，请先执行一次仿真\n";
        return;
    }
    SimulationReport report = buildReport(history_.result());
    ReportWriter::printReport(history_.result(), report, std::cout);
}

// ---------------------------------------------------------------------------
void App::queryMenu() {
    if (!history_.hasData()) {
        std::cout << "  [!] 暂无数据，请先执行一次仿真\n";
        return;
    }
    while (true) {
        std::cout << "\n===== 查询 =====\n"
                     "  1. 按票号查询单个客户\n"
                     "  2. 按业务类别列出客户\n"
                     "  3. 按窗口列出服务过的客户\n"
                     "  4. 逗留时间 Top-K 排行（有序链表）\n"
                     "  5. 未办结客户\n"
                     "  6. 叫号过程日志\n"
                     "  0. 返回\n";
        std::string s;
        if (!readLine("请选择: ", s)) return;
        if (s == "0") return;

        if (s == "1") {
            std::string ticket;
            if (!readLine("票号（如 G007）: ", ticket)) return;
            Customer* c = history_.findByTicket(ticket);
            if (c == nullptr) {
                std::cout << "  未找到该票号\n";
                continue;
            }
            std::cout << "  票号 " << c->ticket << "  " << typeFullName(c->type)
                      << "  状态:" << (c->served() ? "已离店" : "未办结") << "\n"
                      << "  到达 " << Clock::format(c->arriveTime) << "  叫号 "
                      << Clock::format(c->startTime) << "  离开 " << Clock::format(c->endTime)
                      << "  窗口 " << c->windowId << "\n"
                      << "  等候 " << fmt(c->waitTime()) << " 分钟，逗留 " << fmt(c->dwellTime())
                      << " 分钟\n";
        } else if (s == "2") {
            std::string t;
            if (!readLine("类别 G/S: ", t)) return;
            bool ok = true;
            ServiceType type = parseServiceType(t, &ok);
            if (!ok) {
                std::cout << "  [!] 类别应为 G 或 S\n";
                continue;
            }
            std::vector<Customer*> list = history_.findByType(type);
            std::cout << "  " << typeFullName(type) << " 共 " << list.size() << " 人：\n";
            int shown = 0;
            for (Customer* c : list) {
                if (shown++ >= 20) {
                    std::cout << "  ...（仅显示前 20 条）\n";
                    break;
                }
                std::cout << "    " << c->ticket << "  到达 " << Clock::format(c->arriveTime)
                          << "  窗口 " << c->windowId << "  逗留 " << fmt(c->dwellTime()) << "\n";
            }
        } else if (s == "3") {
            int id = 1;
            if (!readInt("窗口编号: ", id)) return;
            std::vector<Customer*> list = history_.findByWindow(id);
            std::cout << "  窗口 " << id << " 共服务 " << list.size() << " 人\n";
            int shown = 0;
            for (Customer* c : list) {
                if (shown++ >= 20) {
                    std::cout << "  ...（仅显示前 20 条）\n";
                    break;
                }
                std::cout << "    " << c->ticket << "  " << typeName(c->type) << "  开始 "
                          << Clock::format(c->startTime) << "  用时 " << fmt(c->plannedDuration)
                          << " 分钟\n";
            }
        } else if (s == "4") {
            int k = 10;
            if (!readInt("K = ", k)) return;
            std::vector<Customer*> list = history_.topByDwell(k);
            std::cout << "  逗留时间最长的 " << list.size() << " 位：\n";
            for (std::size_t i = 0; i < list.size(); ++i) {
                std::cout << "    " << (i + 1) << ". " << list[i]->ticket << "  "
                          << typeName(list[i]->type) << "  逗留 " << fmt(list[i]->dwellTime())
                          << " 分钟（等候 " << fmt(list[i]->waitTime()) << "）\n";
            }
        } else if (s == "5") {
            std::vector<Customer*> list = history_.pending();
            std::cout << "  未办结 " << list.size() << " 人\n";
            for (Customer* c : list) {
                std::cout << "    " << c->ticket << "  到达 " << Clock::format(c->arriveTime)
                          << "\n";
            }
        } else if (s == "6") {
            ReportWriter::printEventLog(history_.result().eventLog, 40, std::cout);
        } else {
            std::cout << "  [!] 无效选项\n";
        }
    }
}

// ---------------------------------------------------------------------------
void App::configMenu() {
    while (true) {
        std::cout << "\n===== 修改参数 =====\n"
                  << "  1. 窗口总数           当前 " << cfg_.windowCount << "\n"
                  << "  2. 特殊窗口数         当前 " << cfg_.specialWindowCount << "\n"
                  << "  3. 营业时间           当前 " << Clock::formatHM(cfg_.openMinute) << "-"
                  << Clock::formatHM(cfg_.closeMinute) << "\n"
                  << "  4. 一般业务时限(分)   当前 " << cfg_.limits.generalMin << "~"
                  << cfg_.limits.generalMax << "\n"
                  << "  5. 特殊业务时限(分)   当前 " << cfg_.limits.specialMin << "~"
                  << cfg_.limits.specialMax << "\n"
                  << "  6. 到达间隔均值(分)   一般 " << cfg_.generalArrivalMean << " / 特殊 "
                  << cfg_.specialArrivalMean << "\n"
                  << "  7. 随机种子           当前 " << cfg_.seed << "\n"
                  << "  8. 保存配置到文件\n"
                  << "  9. 从文件载入配置\n"
                  << "  0. 返回\n";
        std::string s;
        if (!readLine("请选择: ", s)) return;
        if (s == "0") return;
        int iv = 0;
        double dv = 0;
        if (s == "1") {
            iv = cfg_.windowCount;
            if (!readInt("窗口总数: ", iv)) return;
            if (iv <= 0) {
                std::cout << "  [!] 必须为正整数\n";
            } else {
                cfg_.windowCount = iv;
                if (cfg_.specialWindowCount > cfg_.windowCount) cfg_.specialWindowCount = cfg_.windowCount;
            }
        } else if (s == "2") {
            iv = cfg_.specialWindowCount;
            if (!readInt("特殊窗口数: ", iv)) return;
            if (iv < 0 || iv > cfg_.windowCount) {
                std::cout << "  [!] 必须在 0~" << cfg_.windowCount << " 之间\n";
            } else {
                cfg_.specialWindowCount = iv;
            }
        } else if (s == "3") {
            std::string a, b;
            if (!readLine("开始营业 (如 9:00): ", a)) return;
            if (!readLine("停止取号 (如 17:00): ", b)) return;
            double t1 = Clock::parse(a);
            double t2 = Clock::parse(b);
            if (t1 < 0 || t2 < 0 || t2 <= t1) {
                std::cout << "  [!] 时间格式或先后顺序不对\n";
            } else {
                cfg_.openMinute = t1;
                cfg_.closeMinute = t2;
            }
        } else if (s == "4") {
            dv = cfg_.limits.generalMin;
            if (!readDouble("一般业务最短(分): ", dv)) return;
            cfg_.limits.generalMin = dv;
            dv = cfg_.limits.generalMax;
            if (!readDouble("一般业务最长(分): ", dv)) return;
            cfg_.limits.generalMax = dv;
        } else if (s == "5") {
            dv = cfg_.limits.specialMin;
            if (!readDouble("特殊业务最短(分): ", dv)) return;
            cfg_.limits.specialMin = dv;
            dv = cfg_.limits.specialMax;
            if (!readDouble("特殊业务最长(分): ", dv)) return;
            cfg_.limits.specialMax = dv;
        } else if (s == "6") {
            dv = cfg_.generalArrivalMean;
            if (!readDouble("一般业务平均间隔(分): ", dv)) return;
            cfg_.generalArrivalMean = dv;
            dv = cfg_.specialArrivalMean;
            if (!readDouble("特殊业务平均间隔(分): ", dv)) return;
            cfg_.specialArrivalMean = dv;
        } else if (s == "7") {
            iv = static_cast<int>(cfg_.seed);
            if (!readInt("随机种子: ", iv)) return;
            cfg_.seed = static_cast<unsigned>(iv);
        } else if (s == "8") {
            std::string path;
            if (!readLine("保存到文件: ", path)) return;
            std::string err;
            if (saveConfigToFile(path, cfg_, &err)) {
                std::cout << "  已保存: " << path << "\n";
            } else {
                std::cout << "  [!] " << err << "\n";
            }
        } else if (s == "9") {
            std::string path;
            if (!readLine("配置文件路径: ", path)) return;
            std::string err;
            SimulationConfig tmp = cfg_;
            if (loadConfigFromFile(path, tmp, &err)) {
                cfg_ = tmp;
                std::cout << "  已载入配置\n";
            } else {
                std::cout << "  [!] " << err << "\n";
            }
        } else {
            std::cout << "  [!] 无效选项\n";
        }

        std::string err = cfg_.validate();
        if (!err.empty()) std::cout << "  [警告] 当前参数不合法：" << err << "\n";
    }
}

// ---------------------------------------------------------------------------
void App::updateMenu() {
    if (!history_.hasData()) {
        std::cout << "  [!] 暂无数据，请先执行一次仿真\n";
        return;
    }
    while (true) {
        std::cout << "\n===== 修正/更新数据（共 " << history_.result().customers.size()
                  << " 条记录）=====\n"
                     "  1. 修正某票号的逗留时间\n"
                     "  2. 更正某票号的业务类别\n"
                     "  3. 删除一条异常记录\n"
                     "  4. 重新生成统计报表\n"
                     "  0. 返回\n";
        std::string s;
        if (!readLine("请选择: ", s)) return;
        if (s == "0") return;

        std::string ticket, msg;
        if (s == "1") {
            if (!readLine("票号: ", ticket)) return;
            double d = 0;
            if (!readDouble("新的逗留时长(分钟，含等候): ", d)) return;
            if (history_.correctDwell(ticket, d, &msg)) {
                std::cout << "  " << msg << "（离店时刻 "
                          << Clock::format(history_.findByTicket(ticket)->endTime) << "）\n";
            } else {
                std::cout << "  [!] " << msg << "\n";
            }
        } else if (s == "2") {
            if (!readLine("票号: ", ticket)) return;
            std::string t;
            if (!readLine("新类别 G/S: ", t)) return;
            bool ok = true;
            ServiceType type = parseServiceType(t, &ok);
            if (!ok) {
                std::cout << "  [!] 类别应为 G 或 S\n";
                continue;
            }
            if (history_.relabelType(ticket, type, &msg)) {
                std::cout << "  " << msg << "\n";
            } else {
                std::cout << "  [!] " << msg << "\n";
            }
        } else if (s == "3") {
            if (!readLine("票号: ", ticket)) return;
            if (history_.removeRecord(ticket, &msg)) {
                std::cout << "  " << msg << "\n";
            } else {
                std::cout << "  [!] " << msg << "\n";
            }
        } else if (s == "4") {
            SimulationReport report = buildReport(history_.result());
            ReportWriter::printReport(history_.result(), report, std::cout);
        } else {
            std::cout << "  [!] 无效选项\n";
        }
    }
}

// ---------------------------------------------------------------------------
void App::exportMenu() {
    if (!history_.hasData()) {
        std::cout << "  [!] 暂无数据，请先执行一次仿真\n";
        return;
    }
    std::string dir = outDir_;
    std::string error;
    std::vector<std::string> written;
    SimulationReport report = buildReport(history_.result());
    if (!ReportWriter::exportAll(dir, history_.result(), report, written, &error)) {
        std::cout << "  [!] 导出失败：" << error << "\n";
        return;
    }
    std::cout << "  已导出到目录 " << dir << "：\n";
    for (const std::string& f : written) std::cout << "    - " << f << "\n";
}

// ---------------------------------------------------------------------------
void App::compareMenu() {
    // 固定随机种子 => 客流序列完全相同，只改窗口数，做单变量敏感性分析
    std::cout << "\n===== 窗口数量敏感性对比（相同客流，仅改窗口数）=====\n";
    std::cout << "  客流参数：一般业务平均间隔 " << cfg_.generalArrivalMean
              << " 分钟，特殊业务 " << cfg_.specialArrivalMean << " 分钟；种子 "
              << cfg_.seed << "\n\n";
    std::cout << "  窗口  特殊  办结人数  平均逗留  平均等候  窗口利用率  峰值队长\n";
    std::cout << "  " << std::string(66, '-') << "\n";

    for (int n = 2; n <= 8; ++n) {
        for (int sp = 0; sp <= 1; ++sp) {
            int special = std::min(sp, n);
            SimulationConfig c = cfg_;
            c.windowCount = n;
            c.specialWindowCount = special;

            RandomInput src;
            std::vector<InputRecord> records;
            std::vector<std::string> warnings;
            std::string err;
            if (!src.prepare(c, records, warnings, &err)) {
                std::cout << "  [!] " << err << "\n";
                return;
            }
            Bank bank(c);
            bank.loadRecords(records, src.describe());
            SimulationResult r = bank.run();
            SimulationReport rep = buildReport(r);

            std::cout << "  " << std::setw(4) << n << "  " << std::setw(4) << special << "  "
                      << std::setw(8) << rep.totalServed << "  " << std::setw(8)
                      << fmt(rep.all.avgDwell()) << "  " << std::setw(8) << fmt(rep.all.avgWait())
                      << "  " << std::setw(9) << (fmt(rep.windowUtilization * 100, 1) + "%")
                      << "  " << std::setw(8) << (rep.peakGeneral + rep.peakSpecial) << "\n";
        }
    }
    std::cout << "\n  说明：特殊窗口数为 0 时特殊业务无法办理，故只比较 >=1 的情形更有意义。\n";
}

} // namespace bank
