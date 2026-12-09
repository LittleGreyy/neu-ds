#pragma once
// 实体层 · 丙（新增类，对应表 history_correction，人工修正流水）
#include <string>

namespace neu::bank::entity {
struct HistoryCorrection {
    int id = 0;
    int runId = 0;
    int ticket = 0;
    std::string field;
    std::string oldValue;
    std::string newValue;
    std::string reason;
    std::string opTime;
};
} // namespace neu::bank::entity
