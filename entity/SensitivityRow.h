#pragma once
// 实体层 · 丙（对应表 sensitivity_row，窗口数敏感性对比）
#include "entity/SimulationReport.h"

namespace neu::bank::entity {
struct SensitivityRow {
    int id = 0;
    int runId = 0;
    int windows = 0;
    int specialWindows = 0;
    int reportId = 0;
    SimulationReport report;
};
} // namespace neu::bank::entity
