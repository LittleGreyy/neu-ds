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

    // "general"/"g"/"0"/"一般" → General；"special"/"s"/"1"/"特殊" → Special
    static ServiceType parseServiceType(const std::string& text) {
        if (text.empty()) return ServiceType::General;
        char c = text[0];
        if (c == 's' || c == 'S' || c == '1' || c == '2' || c == '\xe7') return ServiceType::Special;
        return ServiceType::General;
    }
};

} // namespace neu::bank::entity
