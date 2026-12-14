#include "service/FileInputStrategy.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "common/TextUtil.h"

namespace neu::bank::service {

namespace {

// 把一行 CSV 按逗号拆开，每个字段去掉首尾空格
std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> parts;
    std::string item;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') {
            parts.push_back(common::trim(item));
            item.clear();
        } else {
            item += line[i];
        }
    }
    parts.push_back(common::trim(item));
    return parts;
}

// 去掉文件开头的 UTF-8 BOM（Excel 另存的 CSV 经常带这个看不见的字符）
std::string removeBom(const std::string& line) {
    if (line.size() >= 3
            && static_cast<unsigned char>(line[0]) == 0xEF
            && static_cast<unsigned char>(line[1]) == 0xBB
            && static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

} // namespace

FileInputStrategy::FileInputStrategy(std::string path) : path_(path) {}

std::string FileInputStrategy::describe() const {
    return "文件输入(" + path_ + ")";
}

std::vector<entity::InputRecord> FileInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;
    std::ifstream in(path_);
    if (!in.is_open()) {
        std::cout << "[文件输入] 打不开 " << path_ << "，本次没有读到记录。\n";
        return out;
    }

    std::string line;
    int lineNo = 0;
    int skipped = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (lineNo == 1) line = removeBom(line);
        line = common::trim(line);
        if (line.empty() || line[0] == '#') continue;      // 空行、注释行

        std::vector<std::string> parts = splitLine(line);
        if (parts.size() < 2) {
            std::cout << "[文件输入] 第 " << lineNo << " 行字段不够，已跳过。\n";
            ++skipped;
            continue;
        }

        int arriveTime = 0;
        if (!common::parseInt(parts[0], arriveTime)) {
            std::cout << "[文件输入] 第 " << lineNo << " 行到达时间不是数字，已跳过。\n";
            ++skipped;
            continue;
        }
        if (arriveTime < cfg.openMinute || arriveTime > cfg.closeMinute) {
            std::cout << "[文件输入] 第 " << lineNo << " 行到达时间 " << arriveTime
                      << " 不在营业时间 " << cfg.openMinute << " ~ " << cfg.closeMinute
                      << " 内，已跳过。\n";
            ++skipped;
            continue;
        }

        entity::InputRecord rec;
        rec.id = static_cast<int>(out.size()) + 1;
        rec.arriveTime = arriveTime;
        rec.type = entity::InputRecord::parseServiceType(parts[1]);

        int low = cfg.limits.minFor(rec.type);
        int high = cfg.limits.maxFor(rec.type);
        int duration = 0;
        if (parts.size() >= 3 && !parts[2].empty() && common::parseInt(parts[2], duration)) {
            rec.hasDuration = true;
            if (duration < low) {
                std::cout << "[文件输入] 第 " << lineNo << " 行时长 " << duration
                          << " 小于下限，按 " << low << " 分钟计算。\n";
                duration = low;
            } else if (duration > high) {
                std::cout << "[文件输入] 第 " << lineNo << " 行时长 " << duration
                          << " 超过上限，按 " << high << " 分钟计算。\n";
                duration = high;
            }
        } else {
            // 没写时长：先用这类业务的平均时长代替，hasDuration 保留 false 让后面知道是估的
            duration = (low + high) / 2;
            if (duration < 1) duration = 1;
            rec.hasDuration = false;
        }
        rec.duration = duration;
        out.push_back(rec);
    }

    std::cout << "[文件输入] " << path_ << " 读入 " << static_cast<int>(out.size()) << " 条记录";
    if (skipped > 0) std::cout << "，跳过 " << skipped << " 行";
    std::cout << "。\n";
    return out;
}

} // namespace neu::bank::service
