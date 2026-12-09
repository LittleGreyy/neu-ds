#pragma once
// 实体层 · 丙（对应表 hour_bucket，分时聚合）
namespace neu::bank::entity {
struct HourBucket {
    int id = 0;
    int runId = 0;
    int hour = 0;
    int generalCount = 0;
    int specialCount = 0;
    int total() const { return generalCount + specialCount; }
};
} // namespace neu::bank::entity
