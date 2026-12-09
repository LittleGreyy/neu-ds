#include "bank/Statistics.h"

#include <algorithm>
#include <cmath>

namespace bank {

SimulationReport buildReport(const SimulationResult& r) {
    SimulationReport rep;
    rep.openMinute = r.config.openMinute;
    rep.closeMinute = r.config.closeMinute;
    rep.windows = r.windows;
    rep.peakGeneral = r.peakGeneral;
    rep.peakSpecial = r.peakSpecial;
    rep.totalArrived = static_cast<int>(r.customers.size());

    double lastLeave = r.config.openMinute;
    for (const Customer& c : r.customers) {
        rep.all.add(c);
        if (c.type == ServiceType::Special) {
            rep.special.add(c);
        } else {
            rep.general.add(c);
        }
        if (c.served()) {
            ++rep.totalServed;
            if (c.endTime > lastLeave) lastLeave = c.endTime;
        }
    }
    rep.unserved = rep.totalArrived - rep.totalServed;
    rep.lastLeaveTime = lastLeave;

    // 观察时长：从开门到“最后一位客户离开”（至少到停止取号时刻）
    double obs = std::max(lastLeave, r.config.closeMinute) - r.config.openMinute;
    rep.observationMinutes = std::max(obs, 1.0 / 60.0);

    // 时间平均队长：面积 / 观察时长
    if (r.observationMinutes > 0) {
        rep.avgQueueGeneral = r.generalQueueArea / r.observationMinutes;
        rep.avgQueueSpecial = r.specialQueueArea / r.observationMinutes;
    }
    rep.avgQueueAll = rep.avgQueueGeneral + rep.avgQueueSpecial;

    // 窗口利用率 = 总忙碌分钟 / (窗口数 × 观察时长)
    double busy = 0.0;
    for (const WindowSnapshot& w : r.windows) busy += w.busyMinutes;
    double capacity = static_cast<double>(r.windows.size()) * rep.observationMinutes;
    rep.windowUtilization = capacity > 0 ? busy / capacity : 0.0;

    // 按小时聚合到达量
    int firstHour = static_cast<int>(r.config.openMinute / 60.0);
    // 停止取号时刻恰好落在整点时，不应多出一个空桶
    int lastHour = static_cast<int>((r.config.closeMinute - 1e-9) / 60.0);
    for (int h = firstHour; h <= lastHour; ++h) {
        HourBucket b;
        b.hour = h;
        rep.hourly.push_back(b);
    }
    for (const Customer& c : r.customers) {
        int h = static_cast<int>(c.arriveTime / 60.0);
        for (HourBucket& b : rep.hourly) {
            if (b.hour == h) {
                if (c.type == ServiceType::Special) {
                    ++b.specialCount;
                } else {
                    ++b.generalCount;
                }
                break;
            }
        }
    }

    return rep;
}

} // namespace bank
