#include "service/StatisticsService.h"

#include <cmath>   // fabs

namespace neu {
namespace bank {
namespace service {

const double StatisticsService::kLittleLawTolerance = 0.15;

// 不知道开门时刻时，按 0 点算
entity::SimulationReport StatisticsService::buildReport(
        const entity::SimulationResult& result) {
    return build(result, 0);
}

entity::SimulationReport StatisticsService::buildReport(
        const entity::SimulationResult& result,
        const entity::SimulationConfig& cfg) {
    return build(result, cfg.openMinute);
}

// -----------------------------------------------------------------------------
// 主计算
// -----------------------------------------------------------------------------
entity::SimulationReport StatisticsService::build(
        const entity::SimulationResult& result, int openMinute) {
    entity::SimulationReport rep;

    rep.runId = result.id;
    rep.openMinute = openMinute;

    rep.observationMinutes = result.observationMinutes;
    if (rep.observationMinutes <= 0) rep.observationMinutes = 1;

    rep.closeMinute = openMinute + rep.observationMinutes;
    rep.totalArrived = result.totalArrived;

    rep.peakGeneral = result.peakGeneral;
    rep.peakSpecial = result.peakSpecial;

    // ---- 遍历每个客户，同时喂三个累加器 + 分时桶 ----
    for (int i = 0; i < (int)result.customers.size(); i++) {
        const entity::Customer& c = result.customers[i];
        if (c.isDeleted) continue;      // 被人工作废的不进统计

        if (c.type == entity::ServiceType::Special) {
            rep.special.add(c);
        } else {
            rep.general.add(c);
        }
        rep.all.add(c);

        // 最后一个离开的时刻
        if (c.endTime > rep.lastLeaveTime) {
            rep.lastLeaveTime = c.endTime;
        }

        // 分时桶：第几个小时 = (到达时刻 - 开门时刻) / 60
        int hour = (c.arriveTime - openMinute) / 60;
        if (hour < 0) hour = 0;         // 开门前到的（数据异常）算第 0 小时

        int found = -1;
        for (int k = 0; k < (int)rep.hourly.size(); k++) {
            if (rep.hourly[k].hour == hour) {
                found = k;
                break;
            }
        }

        if (found < 0) {
            entity::HourBucket bucket;
            bucket.runId = result.id;
            bucket.hour = hour;
            if (c.type == entity::ServiceType::Special) {
                bucket.specialCount = 1;
            } else {
                bucket.generalCount = 1;
            }
            rep.hourly.push_back(bucket);
        } else {
            if (c.type == entity::ServiceType::Special) {
                rep.hourly[found].specialCount = rep.hourly[found].specialCount + 1;
            } else {
                rep.hourly[found].generalCount = rep.hourly[found].generalCount + 1;
            }
        }
    }

    // ---- 人数 ----
    rep.totalServed = rep.all.count;
    rep.totalUnserved = rep.totalArrived - rep.totalServed;
    if (rep.totalUnserved < 0) rep.totalUnserved = 0;

    // ---- 平均队长 = 面积 / 观测分钟数 ----
    rep.avgQueueGeneral = result.generalQueueArea / rep.observationMinutes;
    rep.avgQueueSpecial = result.specialQueueArea / rep.observationMinutes;

    // ---- 窗口利用率 ----
    int windowCount = (int)result.windows.size();
    if (windowCount > 0) {
        int busySum = 0;
        for (int i = 0; i < windowCount; i++) {
            busySum = busySum + result.windows[i].busyMinutes;
        }
        double u = (double)busySum / ((double)windowCount * rep.observationMinutes);
        // 余量期会把忙碌分钟数拉长，可能算出 1.07，这里夹回 [0,1]
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
        rep.windowUtilization = u;
    }

    // ---- 分时桶按小时排好序（插入排序，桶只有十来个） ----
    for (int i = 1; i < (int)rep.hourly.size(); i++) {
        entity::HourBucket key = rep.hourly[i];
        int j = i - 1;
        while (j >= 0 && rep.hourly[j].hour > key.hour) {
            rep.hourly[j + 1] = rep.hourly[j];
            j = j - 1;
        }
        rep.hourly[j + 1] = key;
    }

    // ---- 三个累加器的标签 ----
    rep.general.category = "general";
    rep.special.category = "special";
    rep.all.category = "all";

    rep.general.runId = result.id;
    rep.special.runId = result.id;
    rep.all.runId = result.id;

    return rep;
}

// -----------------------------------------------------------------------------
// 利特尔法则：L = λ × W
//   拿「平均排队人数」和「办结速率 × 平均等待」比，
//   相对误差在 15% 以内就算模型自洽。
//
// 两个队列都空、平均等待也是 0 的时候，理论上 L 应该是 0；
// 这种情况直接判 L 很小就算通过，避免 0/0。
// -----------------------------------------------------------------------------
static bool littleLawOk(double L, int count, double avgWait, int minutes) {
    if (minutes <= 0) return false;

    double lambda = (double)count / minutes;
    double expected = lambda * avgWait;

    if (expected < 0.0001) {
        return L < 0.05;
    }

    double err = (L - expected) / expected;
    if (err < 0) err = -err;      // 取绝对值
    return err < StatisticsService::kLittleLawTolerance;
}

bool StatisticsService::checkLittleLaw(const entity::SimulationReport& report) const {
    bool okGeneral = littleLawOk(report.avgQueueGeneral,
                                 report.general.count,
                                 report.general.avgWait(),
                                 report.observationMinutes);

    bool okSpecial = littleLawOk(report.avgQueueSpecial,
                                 report.special.count,
                                 report.special.avgWait(),
                                 report.observationMinutes);

    return okGeneral && okSpecial;
}

} // service
} // bank
} // neu