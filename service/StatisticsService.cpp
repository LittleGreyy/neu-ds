#include "service/StatisticsService.h"

#include <algorithm>
#include <cmath>
#include "entity/HourBucket.h"

namespace neu::bank::service {

entity::SimulationReport StatisticsService::buildReport(
        const entity::SimulationResult& r) {
    entity::SimulationReport rep;
    rep.runId = r.id;
    rep.openMinute = 0;
    rep.closeMinute = rep.openMinute + r.observationMinutes;
    rep.observationMinutes = r.observationMinutes;
    rep.totalArrived = r.totalArrived;
    rep.peakGeneral = r.peakGeneral;
    rep.peakSpecial = r.peakSpecial;
    rep.avgQueueGeneral = r.observationMinutes > 0
        ? r.generalQueueArea / r.observationMinutes : 0.0;
    rep.avgQueueSpecial = r.observationMinutes > 0
        ? r.specialQueueArea / r.observationMinutes : 0.0;

    rep.general.category = "general";
    rep.special.category = "special";
    rep.all.category = "all";

    int lastLeave = 0;
    long long busyTotal = 0, busyCap = 0;
    for (const auto& c : r.customers) {
        rep.all.add(c);
        if (c.type == entity::ServiceType::Special) rep.special.add(c);
        else rep.general.add(c);
        if (c.endTime > lastLeave) lastLeave = c.endTime;
    }
    rep.lastLeaveTime = lastLeave;
    rep.totalServed = rep.all.count;
    rep.totalUnserved = rep.totalArrived - rep.totalServed;
    for (const auto& w : r.windows) {
        busyTotal += w.busyMinutes;
        busyCap += static_cast<long long>(r.observationMinutes);
    }
    rep.windowUtilization = busyCap > 0 ? double(busyTotal) / double(busyCap) : 0.0;

    // 分时聚合（按到达小时）
    for (const auto& c : r.customers) {
        int h = c.arriveTime / 60;
        auto it = std::find_if(rep.hourly.begin(), rep.hourly.end(),
                               [h](const entity::HourBucket& b) { return b.hour == h; });
        if (it == rep.hourly.end()) {
            entity::HourBucket b; b.hour = h; rep.hourly.push_back(b); it = rep.hourly.end() - 1;
        }
        if (c.type == entity::ServiceType::Special) ++it->specialCount;
        else ++it->generalCount;
    }
    return rep;
}

bool StatisticsService::checkLittleLaw(const entity::SimulationReport& rep) const {
    // L = λW：平均队长 ≈ 到达率 × 平均逗留时间，容差 15%
    if (rep.observationMinutes <= 0 || rep.all.count == 0) return false;
    double lambda = double(rep.totalArrived) / rep.observationMinutes;
    double L = rep.avgQueueGeneral + rep.avgQueueSpecial;
    double expected = lambda * rep.all.avgDwell();
    if (expected <= 0) return true;
    return std::fabs(L - expected) / expected < 0.15;
}

} // namespace neu::bank::service
