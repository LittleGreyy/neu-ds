#pragma once
// 实体层 · 丙 · S3 统计与数据服务域（对应表 simulation_report）
#include <vector>
#include "entity/HourBucket.h"
#include "entity/TypeStat.h"

namespace neu::bank::entity {

struct SimulationReport {
    int id = 0;
    int runId = 0;
    int openMinute = 0;
    int closeMinute = 0;
    int observationMinutes = 0;
    int lastLeaveTime = 0;
    int totalArrived = 0;
    int totalServed = 0;
    int totalUnserved = 0;
    int peakGeneral = 0;
    int peakSpecial = 0;
    double avgQueueGeneral = 0.0;
    double avgQueueSpecial = 0.0;
    double windowUtilization = 0.0;

    TypeStat general;
    TypeStat special;
    TypeStat all;
    std::vector<HourBucket> hourly;
};

} // namespace neu::bank::entity
