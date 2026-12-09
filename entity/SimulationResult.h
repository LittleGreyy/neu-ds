#pragma once
// 实体层 · 乙 · S2 仿真与派号域（对应表 simulation_result）
// 一次仿真 = 一条 SimulationResult，明细按 runId 落在各从表
#include <string>
#include <vector>
#include "entity/Customer.h"
#include "entity/Event.h"
#include "entity/QueueSample.h"
#include "entity/SimulationConfig.h"
#include "entity/WindowSnapshot.h"

namespace neu::bank::entity {

struct SimulationResult {
    int id = 0;                              // 即 runId
    int configId = 0;
    std::string inputDescription;
    std::string inputFile;
    int peakGeneral = 0;
    int peakSpecial = 0;
    double generalQueueArea = 0.0;           // 队长积分（利特尔法则自校验）
    double specialQueueArea = 0.0;
    int observationMinutes = 0;
    int totalArrived = 0;

    std::vector<Customer> customers;
    std::vector<WindowSnapshot> windows;
    std::vector<QueueSample> queueTimeline;
    std::vector<Event> eventLog;
};

} // namespace neu::bank::entity
