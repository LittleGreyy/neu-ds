#include "bank/InputSource.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "bank/Random.h"

namespace bank {
namespace {

std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// 一行拆成字段：含逗号按逗号拆，否则按空白拆
std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    if (line.find(',') != std::string::npos) {
        std::stringstream ss(line);
        std::string seg;
        while (std::getline(ss, seg, ',')) fields.push_back(trim(seg));
    } else {
        std::stringstream ss(line);
        std::string seg;
        while (ss >> seg) fields.push_back(seg);
    }
    return fields;
}

// 把人工指定的时长限制在合法区间内
double clampDuration(double value, ServiceType type, const ServiceLimits& lim,
                     const std::string& who, std::vector<std::string>& warnings) {
    double lo = lim.minFor(type);
    double hi = lim.maxFor(type);
    if (value > hi) {
        warnings.push_back(who + " 的办理时长 " + std::to_string(value).substr(0, 5) +
                           " 分钟超过" + typeName(type) + "业务上限，已截断为 " +
                           std::to_string(hi).substr(0, 5) + " 分钟");
        return hi;
    }
    if (value < lo) {
        // 低于下限不截断，真实业务可能确实很快；仅记录提示
        if (value < 0.05) return 0.05;
        return value;
    }
    return value;
}

double parseDouble(const std::string& s, double fallback) {
    if (s.empty()) return fallback;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) return fallback;
    return v;
}

} // namespace

// ---------------------------------------------------------------------------
ServiceType parseServiceType(const std::string& text, bool* ok) {
    std::string t = lower(trim(text));
    if (ok) *ok = true;
    if (t == "g" || t == "general" || t == "1" || t == "一般" || t == "一般业务" || t == "普通") {
        return ServiceType::General;
    }
    if (t == "s" || t == "special" || t == "2" || t == "特殊" || t == "特殊业务") {
        return ServiceType::Special;
    }
    if (ok) *ok = false;
    return ServiceType::General;
}

// ---------------------------------------------------------------------------
bool RandomInput::prepare(const SimulationConfig& cfg,
                          std::vector<InputRecord>& out,
                          std::vector<std::string>& /*warnings*/,
                          std::string* error) {
    std::string err = cfg.validate();
    if (!err.empty()) {
        if (error) *error = err;
        return false;
    }

    Random rng(cfg.seed);
    out.clear();

    // 两路独立的泊松流：一般业务客流 + 特殊业务客流
    const double means[2] = {cfg.generalArrivalMean, cfg.specialArrivalMean};
    const ServiceType types[2] = {ServiceType::General, ServiceType::Special};

    for (int k = 0; k < 2; ++k) {
        double t = cfg.openMinute + rng.exponential(means[k]);
        int guard = 0;
        while (t < cfg.closeMinute && guard < 20000) {
            InputRecord r;
            r.arriveTime = t;
            r.type = types[k];
            r.hasDuration = false; // 时长留待引擎在叫号时生成
            out.push_back(r);
            t += rng.exponential(means[k]);
            ++guard;
        }
    }

    // 按到达时刻稳定排序，同一时刻保持原有相对次序
    std::stable_sort(out.begin(), out.end(),
                     [](const InputRecord& a, const InputRecord& b) {
                         return a.arriveTime < b.arriveTime;
                     });
    return true;
}

// ---------------------------------------------------------------------------
bool FileInput::parseFile(const std::string& path,
                          std::vector<InputRecord>& out,
                          std::vector<std::string>& warnings,
                          std::string* error) {
    std::ifstream in(path.c_str());
    if (!in) {
        if (error) *error = "无法打开数据文件: " + path;
        return false;
    }

    out.clear();
    std::string line;
    int lineNo = 0;
    int badLines = 0;

    while (std::getline(in, line)) {
        ++lineNo;
        std::string s = trim(line);
        if (s.empty() || s[0] == '#') continue;

        std::vector<std::string> f = splitFields(s);
        if (f.size() < 2) {
            ++badLines;
            warnings.push_back("第 " + std::to_string(lineNo) + " 行字段不足，已跳过");
            continue;
        }

        double arrive = Clock::parse(f[0]);
        if (arrive < 0) {
            // 很可能是表头（如 time,type,duration），静默跳过第一行
            if (lineNo == 1) continue;
            ++badLines;
            warnings.push_back("第 " + std::to_string(lineNo) + " 行时间无法解析：" + f[0] + "，已跳过");
            continue;
        }

        bool ok = true;
        ServiceType type = parseServiceType(f[1], &ok);
        if (!ok) {
            ++badLines;
            warnings.push_back("第 " + std::to_string(lineNo) + " 行业务类型无法识别：" + f[1] + "，已跳过");
            continue;
        }

        InputRecord r;
        r.arriveTime = arrive;
        r.type = type;
        if (f.size() >= 3 && !f[2].empty()) {
            double d = parseDouble(f[2], 0.0);
            if (d > 0) {
                r.hasDuration = true;
                r.duration = d;
            }
        }
        out.push_back(r);
    }

    if (out.empty()) {
        if (error) *error = "数据文件中没有有效记录: " + path;
        return false;
    }
    if (badLines > 0) {
        warnings.push_back("共 " + std::to_string(badLines) + " 行数据被跳过");
    }

    std::stable_sort(out.begin(), out.end(),
                     [](const InputRecord& a, const InputRecord& b) {
                         return a.arriveTime < b.arriveTime;
                     });
    return true;
}

bool FileInput::prepare(const SimulationConfig& cfg,
                        std::vector<InputRecord>& out,
                        std::vector<std::string>& warnings,
                        std::string* error) {
    if (!parseFile(path_, out, warnings, error)) return false;

    // 文件中的时长若超出配置上限，按规则截断并给出提示
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (!out[i].hasDuration) continue;
        std::string who = "第 " + std::to_string(i + 1) + " 条记录";
        out[i].duration = clampDuration(out[i].duration, out[i].type, cfg.limits, who, warnings);
    }
    return true;
}

// ---------------------------------------------------------------------------
bool ManualInput::prepare(const SimulationConfig& cfg,
                          std::vector<InputRecord>& out,
                          std::vector<std::string>& warnings,
                          std::string* error) {
    if (records_.empty()) {
        if (error) *error = "没有录入任何客户";
        return false;
    }
    out.clear();
    for (std::size_t i = 0; i < records_.size(); ++i) {
        InputRecord r = records_[i];
        if (r.hasDuration) {
            std::string who = "第 " + std::to_string(i + 1) + " 位客户";
            r.duration = clampDuration(r.duration, r.type, cfg.limits, who, warnings);
        }
        out.push_back(r);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const InputRecord& a, const InputRecord& b) {
                         return a.arriveTime < b.arriveTime;
                     });
    return true;
}

} // namespace bank
