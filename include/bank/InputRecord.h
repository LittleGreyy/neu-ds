// InputRecord.h —— 输入域对象：一条“来客记录”
//
// 三种输入方式（随机 / 文件 / 人工）最终都归一到 InputRecord 数组，
// 再交给仿真引擎。这样引擎只面向一种数据形态，输入方式可以无限扩展
// （例如将来接入数据库或实时接口）而不改动核心算法。
#pragma once

#include <string>

#include "bank/Types.h"

namespace bank {

struct InputRecord {
    double arriveTime = 0.0;      // 到达时刻（当日分钟数）
    ServiceType type = ServiceType::General;
    double duration = 0.0;        // 计划办理时长；<=0 表示由引擎随机生成
    bool hasDuration = false;     // 是否人工指定了时长
};

// 业务类型字符串解析：支持 G/S、general/special、一般/特殊（大小写不敏感）
ServiceType parseServiceType(const std::string& text, bool* ok);

} // namespace bank
