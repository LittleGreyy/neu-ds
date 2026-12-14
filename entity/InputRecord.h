#pragma once
// 实体层 · 甲 · S1 输入与配置域（对应表 input_record）
#include <string>
#include "entity/Enums.h"

namespace neu::bank::entity {

struct InputRecord {
    int id = 0;
    int runId = 0;
    int arriveTime = 0;
    ServiceType type = ServiceType::General;
    int duration = 0;
    bool hasDuration = false;

    // "general"/"g"/"0"/"一般" → General；"special"/"s"/"1"/"2"/"特殊" → Special
    // 调用前请先把 text 首尾空格去掉（CSV 和人工输入都会先 trim）
    static ServiceType parseServiceType(const std::string& text) {
        if (text.empty()) return ServiceType::General;
        if (text == "1" || text == "2" || text == "特殊") return ServiceType::Special;
        char first = text[0];
        if (first == 's' || first == 'S') return ServiceType::Special;
        return ServiceType::General;   // 其余一律按一般业务处理
    }
};

} // namespace neu::bank::entity
