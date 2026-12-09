#include "bank/ReportWriter.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace bank {
namespace {

// ---- 终端对齐：中文按 2 列宽计算 ----
std::size_t displayWidth(const std::string& s) {
    std::size_t w = 0;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        int len = 1;
        if ((c & 0x80) == 0x00) {
            len = 1;
            w += 1;
        } else if ((c & 0xE0) == 0xC0) {
            len = 2;
            w += 1; // 拉丁扩展、° 等
        } else if ((c & 0xF0) == 0xE0) {
            len = 3;
            w += 2; // 中日韩字符
        } else {
            len = 4;
            w += 2;
        }
        i += static_cast<std::size_t>(len);
    }
    return w;
}

std::string padRight(const std::string& s, std::size_t width) {
    std::size_t w = displayWidth(s);
    if (w >= width) return s;
    return s + std::string(width - w, ' ');
}

std::string padLeft(const std::string& s, std::size_t width) {
    std::size_t w = displayWidth(s);
    if (w >= width) return s;
    return std::string(width - w, ' ') + s;
}

std::string num(double v, int prec = 2) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(prec) << v;
    return os.str();
}

std::string pct(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(1) << (v * 100.0) << "%";
    return os.str();
}

std::string bar(double ratio, int maxWidth) {
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    int n = static_cast<int>(ratio * maxWidth + 0.5);
    return std::string(static_cast<std::size_t>(n), '#');
}

// 逐级创建目录（等价于 mkdir -p）：先建父目录，再建子目录。
// 不用 std::filesystem 是为了兼容老版本 MinGW（GCC 8 需额外链接 stdc++fs）。
bool ensureDirectory(const std::string& dir) {
    if (dir.empty()) return false;
    std::string prefix;
    std::size_t i = 0;
    // 跳过 Windows 盘符（C:\ 或 C:/）
    if (dir.size() >= 2 && dir[1] == ':') {
        prefix = dir.substr(0, 2);
        i = 2;
    }
    for (; i <= dir.size(); ++i) {
        if (i == dir.size() || dir[i] == '/' || dir[i] == '\\') {
            std::string cur = dir.substr(0, i);
            if (cur.empty() || cur == prefix) continue;
            bool ok;
#ifdef _WIN32
            ok = _mkdir(cur.c_str()) == 0 || errno == EEXIST;
#else
            ok = mkdir(cur.c_str(), 0755) == 0 || errno == EEXIST;
#endif
            if (!ok) return false;
        }
    }
    return true;
}

std::string csvEscape(const std::string& s) {
    if (s.find(',') == std::string::npos && s.find('"') == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

std::string stateName(CustomerState s) {
    switch (s) {
        case CustomerState::Waiting: return "未叫号";
        case CustomerState::Serving: return "办理中";
        case CustomerState::Finished: return "已离店";
    }
    return "未知";
}

const char* kLine = "--------------------------------------------------------------------------------";

} // namespace

// ---------------------------------------------------------------------------
void ReportWriter::printReport(const SimulationResult& result, const SimulationReport& report,
                               std::ostream& os) {
    const SimulationConfig& cfg = result.config;

    os << "\n" << std::string(84, '=') << "\n";
    os << "                      银行客户业务模拟 —— 营业日统计报告\n";
    os << std::string(84, '=') << "\n";
    os << "数据来源 : " << (result.inputDescription.empty() ? "未注明" : result.inputDescription) << "\n";
    os << "参数配置 : " << cfg.summary() << "\n";
    os << "观察区间 : " << Clock::format(cfg.openMinute) << " ~ "
       << Clock::format(report.lastLeaveTime) << "（" << num(report.observationMinutes, 1)
       << " 分钟）\n";
    os << kLine << "\n";

    // ---- 1 总体 ----
    os << "【1】总体概况\n";
    os << "  " << padRight("来客总数", 22) << padLeft(std::to_string(report.totalArrived), 8) << " 人\n";
    os << "  " << padRight("办结人数", 22) << padLeft(std::to_string(report.totalServed), 8) << " 人";
    if (report.unserved > 0) {
        os << "（未办结 " << report.unserved << " 人）";
    }
    os << "\n";
    os << "  " << padRight("平均逗留时间", 22) << padLeft(num(report.all.avgDwell()), 8) << " 分钟\n";
    os << "  " << padRight("平均等候时间", 22) << padLeft(num(report.all.avgWait()), 8) << " 分钟\n";
    os << "  " << padRight("平均办理时间", 22)
       << padLeft(num(report.all.avgDwell() - report.all.avgWait()), 8) << " 分钟\n";
    os << "  " << padRight("窗口平均利用率", 22) << padLeft(pct(report.windowUtilization), 8) << "\n";
    os << "  " << padRight("队列峰值", 22) << " 一般 " << report.peakGeneral << " 人 / 特殊 "
       << report.peakSpecial << " 人\n";
    os << "  " << padRight("时间平均队长", 22) << " 一般 " << num(report.avgQueueGeneral)
       << " 人 / 特殊 " << num(report.avgQueueSpecial) << " 人\n";
    os << kLine << "\n";

    // ---- 2 分类统计 ----
    os << "【2】分类统计（需求核心：按业务类别统计逗留时间与人数）\n";
    os << "  " << padRight("业务类别", 12) << padRight("人数", 8) << padRight("占比", 10)
       << padRight("平均等候", 12) << padRight("最长等候", 12) << padRight("平均逗留", 12)
       << padRight("最长逗留", 12) << "逗留标准差\n";
    os << "  " << std::string(80, '-') << "\n";

    struct Row {
        const char* name;
        const TypeStat& stat;
    };
    Row rows[3] = {{"一般业务", report.general}, {"特殊业务", report.special}, {"合计", report.all}};
    for (const Row& r : rows) {
        double share = report.totalServed > 0
                           ? static_cast<double>(r.stat.count) / report.totalServed
                           : 0.0;
        os << "  " << padRight(r.name, 12) << padLeft(std::to_string(r.stat.count), 6) << "  "
           << padLeft(pct(share), 8) << "  " << padLeft(num(r.stat.avgWait()), 10) << "  "
           << padLeft(num(r.stat.maxWait), 10) << "  " << padLeft(num(r.stat.avgDwell()), 10)
           << "  " << padLeft(num(r.stat.maxDwell), 10) << "  " << num(r.stat.sdDwell()) << "\n";
    }
    os << kLine << "\n";

    // ---- 3 窗口 ----
    os << "【3】窗口工作量\n";
    printWindowTable(report, os);
    os << kLine << "\n";

    // ---- 4 分时段 ----
    os << "【4】分时段来客量\n";
    printHourlyChart(report, os);
    os << kLine << "\n";

    // ---- 5 Top 客户 ----
    os << "【5】逗留时间最长的 5 位客户\n";
    std::vector<Customer> sorted = result.customers;
    std::sort(sorted.begin(), sorted.end(), [](const Customer& a, const Customer& b) {
        return a.dwellTime() > b.dwellTime();
    });
    os << "  " << padRight("票号", 8) << padRight("类别", 8) << padRight("到达", 12)
       << padRight("叫号", 12) << padRight("离开", 12) << padRight("窗口", 6)
       << padRight("等候", 10) << "逗留\n";
    for (std::size_t i = 0; i < sorted.size() && i < 5; ++i) {
        const Customer& c = sorted[i];
        os << "  " << padRight(c.ticket, 8) << padRight(typeName(c.type), 8)
           << padRight(Clock::format(c.arriveTime), 12) << padRight(Clock::format(c.startTime), 12)
           << padRight(Clock::format(c.endTime), 12)
           << padLeft(std::to_string(c.windowId), 4) << "  "
           << padLeft(num(c.waitTime()), 8) << "  " << num(c.dwellTime()) << "\n";
    }
    os << kLine << "\n";

    // ---- 6 模型校验 ----
    double lambda = report.observationMinutes > 0
                        ? report.totalServed / report.observationMinutes
                        : 0.0;
    double predicted = lambda * report.all.avgWait();
    double err = predicted > 1e-9 ? (predicted - report.avgQueueAll) / predicted * 100.0 : 0.0;
    os << "【6】模型校验（利特尔法则 Lq = λ × Wq）\n";
    os << "  到达率 λ = " << num(lambda, 4) << " 人/分钟，平均等候 Wq = "
       << num(report.all.avgWait()) << " 分钟\n";
    os << "  理论平均队长 λ×Wq = " << num(predicted) << " 人，实测时间平均队长 = "
       << num(report.avgQueueAll) << " 人，相对偏差 " << num(err) << "%\n";
    os << std::string(84, '=') << "\n\n";
}

// ---------------------------------------------------------------------------
void ReportWriter::printWindowTable(const SimulationReport& report, std::ostream& os) {
    os << "  " << padRight("窗口", 6) << padRight("类型", 10) << padRight("一般", 8)
       << padRight("特殊", 8) << padRight("代一般", 8) << padRight("忙碌(分)", 12)
       << padRight("利用率", 10) << "说明\n";
    os << "  " << std::string(78, '-') << "\n";
    for (const WindowSnapshot& w : report.windows) {
        double util = report.observationMinutes > 0 ? w.busyMinutes / report.observationMinutes : 0.0;
        os << "  " << padLeft(std::to_string(w.id), 4) << "  "
           << padRight(w.specialCapable ? "特殊窗口" : "普通窗口", 10)
           << padLeft(std::to_string(w.servedGeneral), 6) << "  "
           << padLeft(std::to_string(w.servedSpecial), 6) << "  "
           << padLeft(std::to_string(w.borrowedForGeneral), 6) << "  "
           << padLeft(num(w.busyMinutes, 1), 10) << "  " << padLeft(pct(util), 8) << "\n";
    }
}

// ---------------------------------------------------------------------------
void ReportWriter::printHourlyChart(const SimulationReport& report, std::ostream& os) {
    int maxCount = 1;
    for (const HourBucket& b : report.hourly) maxCount = std::max(maxCount, b.total());
    for (const HourBucket& b : report.hourly) {
        char label[8];
        std::snprintf(label, sizeof(label), "%02d:00", b.hour);
        os << "  " << label << "  " << padRight(bar(static_cast<double>(b.total()) / maxCount, 34), 36)
           << padLeft(std::to_string(b.total()), 4) << " 人  (一般 " << b.generalCount
           << " / 特殊 " << b.specialCount << ")\n";
    }
}

// ---------------------------------------------------------------------------
void ReportWriter::printCustomerList(const std::vector<Customer>& customers, std::size_t limit,
                                     std::ostream& os) {
    os << "  " << padRight("票号", 8) << padRight("类别", 8) << padRight("到达", 12)
       << padRight("叫号", 12) << padRight("离开", 12) << padRight("窗口", 6)
       << padRight("等候", 10) << padRight("逗留", 10) << "状态\n";
    os << "  " << std::string(84, '-') << "\n";
    std::size_t n = 0;
    for (const Customer& c : customers) {
        if (n >= limit) break;
        ++n;
        os << "  " << padRight(c.ticket, 8) << padRight(typeName(c.type), 8)
           << padRight(Clock::format(c.arriveTime), 12) << padRight(Clock::format(c.startTime), 12)
           << padRight(Clock::format(c.endTime), 12) << padLeft(std::to_string(c.windowId), 4)
           << "  " << padLeft(num(c.waitTime()), 8) << "  " << padLeft(num(c.dwellTime()), 8)
           << "  " << stateName(c.state) << "\n";
    }
    if (customers.size() > limit) {
        os << "  ... 共 " << customers.size() << " 条，仅显示前 " << limit << " 条\n";
    }
}

// ---------------------------------------------------------------------------
void ReportWriter::printEventLog(const std::vector<std::string>& log, std::size_t limit,
                                 std::ostream& os) {
    std::size_t n = 0;
    for (const std::string& line : log) {
        if (n >= limit) break;
        os << "  " << line << "\n";
        ++n;
    }
    if (log.size() > limit) {
        os << "  ... 共 " << log.size() << " 条日志，仅显示前 " << limit << " 条\n";
    }
}

// ---------------------------------------------------------------------------
bool ReportWriter::exportText(const std::string& path, const SimulationResult& result,
                              const SimulationReport& report, std::string* error) {
    std::ofstream out(path.c_str());
    if (!out) {
        if (error) *error = "无法写入报表文件: " + path;
        return false;
    }
    printReport(result, report, out);
    out << "【附】叫号过程日志（前 200 条）\n";
    printEventLog(result.eventLog, 200, out);
    return true;
}

// ---------------------------------------------------------------------------
bool ReportWriter::exportAll(const std::string& dir, const SimulationResult& result,
                             const SimulationReport& report, std::vector<std::string>& written,
                             std::string* error) {
    if (!ensureDirectory(dir)) {
        if (error) *error = "无法创建输出目录: " + dir;
        return false;
    }

    const std::string sep = (dir.back() == '/' || dir.back() == '\\') ? "" : "/";

    // ---- customers.csv ----
    {
        std::string path = dir + sep + "customers.csv";
        std::ofstream out(path.c_str());
        if (!out) {
            if (error) *error = "无法写入: " + path;
            return false;
        }
        out << "id,ticket,type,arrive,service_start,service_end,window,wait_min,dwell_min,state\n";
        for (const Customer& c : result.customers) {
            out << c.id << "," << c.ticket << "," << typeFullName(c.type) << ","
                << Clock::format(c.arriveTime) << "," << Clock::format(c.startTime) << ","
                << Clock::format(c.endTime) << "," << c.windowId << "," << num(c.waitTime(), 2)
                << "," << num(c.dwellTime(), 2) << "," << stateName(c.state) << "\n";
        }
        written.push_back(path);
    }

    // ---- windows.csv ----
    {
        std::string path = dir + sep + "windows.csv";
        std::ofstream out(path.c_str());
        if (!out) {
            if (error) *error = "无法写入: " + path;
            return false;
        }
        out << "window,type,served_general,served_special,borrowed_general,busy_min,utilization\n";
        for (const WindowSnapshot& w : result.windows) {
            double util = report.observationMinutes > 0 ? w.busyMinutes / report.observationMinutes : 0;
            out << w.id << "," << (w.specialCapable ? "特殊窗口" : "普通窗口") << ","
                << w.servedGeneral << "," << w.servedSpecial << "," << w.borrowedForGeneral << ","
                << num(w.busyMinutes, 2) << "," << num(util, 4) << "\n";
        }
        written.push_back(path);
    }

    // ---- hourly.csv ----
    {
        std::string path = dir + sep + "hourly.csv";
        std::ofstream out(path.c_str());
        if (!out) {
            if (error) *error = "无法写入: " + path;
            return false;
        }
        out << "hour,general,special,total\n";
        for (const HourBucket& b : report.hourly) {
            out << b.hour << "," << b.generalCount << "," << b.specialCount << "," << b.total()
                << "\n";
        }
        written.push_back(path);
    }

    // ---- summary.csv ----
    {
        std::string path = dir + sep + "summary.csv";
        std::ofstream out(path.c_str());
        if (!out) {
            if (error) *error = "无法写入: " + path;
            return false;
        }
        out << "item,value\n";
        out << "数据来源," << csvEscape(result.inputDescription) << "\n";
        out << "窗口总数," << result.config.windowCount << "\n";
        out << "特殊窗口数," << result.config.specialWindowCount << "\n";
        out << "营业开始," << Clock::format(result.config.openMinute) << "\n";
        out << "停止取号," << Clock::format(result.config.closeMinute) << "\n";
        out << "观察时长(分钟)," << num(report.observationMinutes, 2) << "\n";
        out << "来客总数," << report.totalArrived << "\n";
        out << "办结人数," << report.totalServed << "\n";
        out << "未办结人数," << report.unserved << "\n";
        out << "一般业务人数," << report.general.count << "\n";
        out << "特殊业务人数," << report.special.count << "\n";
        out << "一般业务平均逗留(分钟)," << num(report.general.avgDwell()) << "\n";
        out << "特殊业务平均逗留(分钟)," << num(report.special.avgDwell()) << "\n";
        out << "总体平均逗留(分钟)," << num(report.all.avgDwell()) << "\n";
        out << "总体平均等候(分钟)," << num(report.all.avgWait()) << "\n";
        out << "窗口利用率," << num(report.windowUtilization, 4) << "\n";
        out << "队列峰值一般," << report.peakGeneral << "\n";
        out << "队列峰值特殊," << report.peakSpecial << "\n";
        out << "时间平均队长一般," << num(report.avgQueueGeneral, 4) << "\n";
        out << "时间平均队长特殊," << num(report.avgQueueSpecial, 4) << "\n";
        written.push_back(path);
    }

    // ---- report.txt ----
    {
        std::string path = dir + sep + "report.txt";
        if (!exportText(path, result, report, error)) return false;
        written.push_back(path);
    }

    return true;
}

} // namespace bank
