#include "service/ManualInputStrategy.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "common/TextUtil.h"

namespace neu::bank::service {

namespace {

// "10,general,3" 和 "10 general 3" 两种写法都支持，统一换成空格再拆分
std::string commaToSpace(const std::string& text) {
    std::string s = text;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ',' || s[i] == '\t') s[i] = ' ';
    }
    return s;
}

} // namespace

std::string ManualInputStrategy::describe() const { return "人工输入"; }

std::vector<entity::InputRecord> ManualInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;
    std::cout << "人工输入：每行写「到达分钟 业务类型 时长」，例如 10 general 3；"
              << "输入空行结束。\n";

    std::string line;
    while (true) {
        std::cout << "第 " << (static_cast<int>(out.size()) + 1) << " 条：";
        if (!std::getline(std::cin, line)) break;          // Ctrl+Z 或者输入结束
        line = common::trim(line);
        if (line.empty()) break;

        std::istringstream in(commaToSpace(line));
        std::string arriveText, typeText, durationText;
        in >> arriveText >> typeText >> durationText;

        int arriveTime = 0;
        int duration = 0;
        if (!common::parseInt(arriveText, arriveTime)
                || !common::parseInt(durationText, duration)) {
            std::cout << "  格式不对，应该是：到达分钟 类型 时长（例如 10 general 3），请重输。\n";
            continue;
        }
        if (arriveTime < cfg.openMinute || arriveTime > cfg.closeMinute) {
            std::cout << "  到达时间要在 " << cfg.openMinute << " ~ " << cfg.closeMinute
                      << " 分钟之间，请重输。\n";
            continue;
        }
        if (duration <= 0) {
            std::cout << "  时长必须是正数，请重输。\n";
            continue;
        }

        entity::InputRecord rec;
        rec.id = static_cast<int>(out.size()) + 1;
        rec.arriveTime = arriveTime;
        rec.type = entity::InputRecord::parseServiceType(typeText);
        rec.hasDuration = true;

        int low = cfg.limits.minFor(rec.type);
        int high = cfg.limits.maxFor(rec.type);
        if (duration < low) {
            std::cout << "  时长比下限小，按 " << low << " 分钟计算。\n";
            duration = low;
        } else if (duration > high) {
            std::cout << "  时长超过上限，按 " << high << " 分钟计算。\n";
            duration = high;
        }
        rec.duration = duration;

        out.push_back(rec);
        std::cout << "  已录入 #" << rec.id << "：" << entity::typeName(rec.type)
                  << "，第 " << rec.arriveTime << " 分钟到达，预计 "
                  << rec.duration << " 分钟。\n";
    }

    std::cout << "人工输入结束，共 " << static_cast<int>(out.size()) << " 条。\n";
    return out;
}

} // namespace neu::bank::service
