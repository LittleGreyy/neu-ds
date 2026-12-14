#pragma once
// =============================================================================
// entity/SensitivityRow.h —— 实体层 · 敏感性分析里的一行（对应表 sensitivity_row）
// -----------------------------------------------------------------------------
// 【什么是敏感性分析】
//   同一个来客批次，分别开 2、3、4、5、6 个窗口各跑一遍，
//   看「平均等待时间」怎么变 —— 这就是「窗口数对等待时间的敏感程度」。
//   行长这样：
//     窗口 2 个 → 平均等待 12.3 分钟
//     窗口 3 个 → 平均等待  7.8 分钟
//     ...
//   经理拿这张表就能说「再开一个窗口能省几分钟」。
//
// 【为什么既存 reportId 又存 report】
//   reportId 是数据库里那张报表的主键，落库时用；
//   report 是内存里的整份报表，算完马上要打印/比较，不用再回数据库查一次。
//   落库时 report 字段被 Dao 忽略，因为它归 simulation_report 表管。
// =============================================================================

#include "entity/SimulationReport.h"

namespace neu {
namespace bank {
namespace entity {

struct SensitivityRow {
    int id = 0;                 // 数据库主键
    int runId = 0;              // 分析批次号（注意：不是被仿真的那次 run）
    int windows = 0;            // 这次开了几个窗口
    int specialWindows = 0;     // 其中几个是特殊窗口
    int reportId = 0;           // 对应报表在 simulation_report 表里的 id

    SimulationReport report;    // 这次跑的完整报表（内存用，不落库）
};

} // entity
} // bank
} // neu