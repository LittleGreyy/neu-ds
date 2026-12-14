#include "service/FileInputStrategy.h"

#include <cstdlib>   // atoi
#include <fstream>
#include <iostream>

namespace neu {
namespace bank {
namespace service {

// -----------------------------------------------------------------------------
// 把一行按逗号切开，返回每一段
// 例："3,general,4" → ["3", "general", "4"]
// 不用 stringstream，手写 find + substr，最好懂。
// -----------------------------------------------------------------------------
static std::vector<std::string> splitByComma(const std::string& line) {
    std::vector<std::string> parts;
    std::string current;

    for (int i = 0; i < (int)line.size(); i++) {
        char c = line[i];
        if (c == ',') {
            parts.push_back(current);
            current = "";
        } else {
            current += c;
        }
    }
    parts.push_back(current);   // 最后一段
    return parts;
}

FileInputStrategy::FileInputStrategy(const std::string& path) {
    path_ = path;
}

std::string FileInputStrategy::describe() const {
    return "文件：" + path_;
}

// -----------------------------------------------------------------------------
// 逐行读，每行解析成一条 InputRecord。
// 解析不了的行跳过，并在 stderr 提醒一句 —— 不因为一行脏数据就全盘失败。
// -----------------------------------------------------------------------------
std::vector<entity::InputRecord> FileInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;

    std::ifstream in(path_.c_str());
    if (!in.is_open()) {
        std::cerr << "[警告] 打不开输入文件：" << path_ << "，本次没有来客。\n";
        return out;
    }

    std::string line;
    while (std::getline(in, line)) {
        // 去掉 Windows 换行留下的 \r
        if (line.size() > 0 && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.size() == 0) continue;
        if (line[0] == '#') continue;

        std::vector<std::string> parts = splitByComma(line);

        // 第一行可能是表头，数字解析失败就跳过
        int arrive = atoi(parts[0].c_str());

        // 表头 "arrive,type,duration" 的第一列不是数字，atoi 得到 0，
        // 会和一个真的「0 分钟到达」混淆，所以再检查首字符是不是数字
        if (parts[0].size() == 0) continue;
        char first = parts[0][0];
        if (!(first >= '0' && first <= '9')) continue;

        entity::InputRecord rec;
        rec.arriveTime = arrive;

        if (parts.size() >= 2) {
            rec.type = entity::InputRecord::parseServiceType(parts[1]);
        } else {
            rec.type = entity::ServiceType::General;
        }

        if (parts.size() >= 3 && parts[2].size() > 0) {
            rec.duration = atoi(parts[2].c_str());
            rec.hasDuration = true;
        } else {
            rec.duration = 0;
            rec.hasDuration = false;
        }

        out.push_back(rec);
    }

    // 如果文件里已经写了超范围的时长，这里夹一下，别让单行脏数据破坏仿真
    for (int i = 0; i < (int)out.size(); i++) {
        if (out[i].hasDuration) {
            int lo = cfg.limits.minFor(out[i].type);
            int hi = cfg.limits.maxFor(out[i].type);
            if (out[i].duration < lo) out[i].duration = lo;
            if (out[i].duration > hi) out[i].duration = hi;
        }
        out[i].id = i + 1;
        out[i].runId = 0;
    }

    return out;
}

} // service
} // bank
} // neu