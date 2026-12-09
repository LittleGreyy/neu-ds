#pragma once
// 实体层 · 乙（对应表 queue_sample，队长积分用）
namespace neu::bank::entity {
struct QueueSample {
    int id = 0;
    int runId = 0;
    int time = 0;
    int generalSize = 0;
    int specialSize = 0;
};
} // namespace neu::bank::entity
