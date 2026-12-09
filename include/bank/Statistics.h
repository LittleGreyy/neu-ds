// Statistics.h —— 分类统计（把仿真结果加工成管理层看得懂的指标）
#pragma once

#include <cmath>
#include <vector>

#include "bank/Result.h"

namespace bank {

// 一类业务的统计量。用“和 / 平方和”的在线累加方式，避免为了算标准差
// 再存一遍明细；同时保留最大值、最小值，便于发现异常客户。
struct TypeStat {
    int count = 0;
    double sumWait = 0.0;
    double sumDwell = 0.0;
    double sumDwellSq = 0.0;
    double maxWait = 0.0;
    double maxDwell = 0.0;
    double minDwell = 0.0;

    void add(const Customer& c) {
        if (!c.served()) return;
        double w = c.waitTime();
        double d = c.dwellTime();
        if (count == 0 || d < minDwell) minDwell = d;
        if (d > maxDwell) maxDwell = d;
        if (w > maxWait) maxWait = w;
        ++count;
        sumWait += w;
        sumDwell += d;
        sumDwellSq += d * d;
    }

    double avgWait() const { return count > 0 ? sumWait / count : 0.0; }
    double avgDwell() const { return count > 0 ? sumDwell / count : 0.0; }

    // 样本标准差：衡量“服务体验是否稳定”
    double sdDwell() const {
        if (count < 2) return 0.0;
        double mean = avgDwell();
        double var = (sumDwellSq - count * mean * mean) / (count - 1);
        return var > 0 ? std::sqrt(var) : 0.0;
    }
};

// 按小时聚合的到达人数（用于画客流曲线 / 排班建议）
struct HourBucket {
    int hour = 0;
    int generalCount = 0;
    int specialCount = 0;
    int total() const { return generalCount + specialCount; }
};

struct SimulationReport {
    double openMinute = 0.0;
    double closeMinute = 0.0;
    double observationMinutes = 1.0; // 观察时长（分母，防空除）
    double lastLeaveTime = 0.0;      // 最后一位客户离开的时刻

    int totalArrived = 0;
    int totalServed = 0;
    int unserved = 0;

    TypeStat general;
    TypeStat special;
    TypeStat all;

    int peakGeneral = 0;
    int peakSpecial = 0;
    double avgQueueGeneral = 0.0; // 时间平均队长（Little 定律中的 L）
    double avgQueueSpecial = 0.0;
    double avgQueueAll = 0.0;

    double windowUtilization = 0.0; // 全部窗口的忙碌时间占比

    std::vector<WindowSnapshot> windows;
    std::vector<HourBucket> hourly;
};

// 由仿真原始结果计算报表；纯函数，不修改输入。
SimulationReport buildReport(const SimulationResult& result);

} // namespace bank
