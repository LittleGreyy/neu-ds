#pragma once
// =============================================================================
// entity/HistoryCorrection.h —— 实体层 · 一条人工修改流水（对应表 history_correction）
// -----------------------------------------------------------------------------
// 谁在什么时候、因为什么，把某一单的哪个字段从旧值改成了新值。
// 例：
//   ticket=7, field="plannedDuration", old="5", new="12",
//   reason="客户临时加办业务，柜员现场确认", opTime="2026-12-14 10:03:21"
//
// 【这是审计日志，只能追加】
//   写错了也不能删、不能改，只能再追加一条「反向记录」说清楚。
//   所以业务代码里只调用 insert，从来不调 update / deleteById。
// =============================================================================

#include <string>

namespace neu {
namespace bank {
namespace entity {

struct HistoryCorrection {
    int id = 0;
    int runId = 0;
    int ticket = 0;             // 改的是哪一单（票号）

    std::string field;          // 字段名，如 plannedDuration / endTime
    std::string oldValue;       // 改之前的值（字符串，方便记任意类型）
    std::string newValue;       // 改之后的值
    std::string reason;         // 修改原因（审计必须有）
    std::string opTime;         // 操作时间 "YYYY-MM-DD HH:MM:SS"
};

} // entity
} // bank
} // neu