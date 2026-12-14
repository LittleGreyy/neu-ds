#include "service/ManualInputStrategy.h"

#include <cstdio>    // sscanf
#include <iostream>

namespace neu {
namespace bank {
namespace service {

std::string ManualInputStrategy::describe() const {
    return "手动输入";
}

// -----------------------------------------------------------------------------
// 一行一个客户：15 general 4
// 用 sscanf 一次读三个值，返回 3 说明格式正确。
// 把逗号先换成空格，这样 "15,general,4" 也能读。
// -----------------------------------------------------------------------------
std::vector<entity::InputRecord> ManualInputStrategy::prepare(
        const entity::SimulationConfig& cfg) {
    std::vector<entity::InputRecord> out;

    std::cout << "请一行输入一个客户：到达分钟 类型 办理时长（空行或 end 结束）\n";
    std::cout << "例：5 general 4\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;    // 输入流结束

        if (line == "end" || line == "END") break;
        if (line.size() == 0) break;

        // 逗号换空格
        for (int i = 0; i < (int)line.size(); i++) {
            if (line[i] == ',') line[i] = ' ';
        }

        int arrive = 0;
        int duration = 0;
        char typeText[32];
        typeText[0] = '\0';

        int n = sscanf(line.c_str(), "%d %31s %d", &arrive, typeText, &duration);
        if (n < 2) {
            std::cout << "格式不对，请重输（例：5 general 4）\n";
            continue;
        }

        entity::InputRecord rec;
        rec.arriveTime = arrive;
        rec.type = entity::InputRecord::parseServiceType(std::string(typeText));

        if (n >= 3) {
            rec.duration = duration;
            rec.hasDuration = true;
        } else {
            rec.duration = 0;
            rec.hasDuration = false;
        }

        // 夹到合法范围
        if (rec.hasDuration) {
            int lo = cfg.limits.minFor(rec.type);
            int hi = cfg.limits.maxFor(rec.type);
            if (rec.duration < lo) rec.duration = lo;
            if (rec.duration > hi) rec.duration = hi;
        }

        out.push_back(rec);
    }

    for (int i = 0; i < (int)out.size(); i++) {
        out[i].id = i + 1;
        out[i].runId = 0;
    }
    return out;
}

} // service
} // bank
} // neu