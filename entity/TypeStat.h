#pragma once
// 实体层 · 丙 · S3 统计与数据服务域（对应表 type_stat）
#include <cmath>
#include <string>
#include "entity/Customer.h"

namespace neu::bank::entity {

struct TypeStat {
    int id = 0;
    int runId = 0;
    std::string category = "all";         // general / special / all
    int count = 0;
    long long sumWait = 0;
    long long sumDwell = 0;
    long long sumDwellSq = 0;
    int maxWait = 0;
    int maxDwell = 0;
    int minDwell = 0x7fffffff;

    void add(const Customer& c) {
        int w = c.waitTime(), d = c.dwellTime();
        if (w < 0 || d < 0) return;
        ++count;
        sumWait += w; sumDwell += d; sumDwellSq += 1LL * d * d;
        if (w > maxWait) maxWait = w;
        if (d > maxDwell) maxDwell = d;
        if (d < minDwell) minDwell = d;
    }
    double avgWait() const { return count ? double(sumWait) / count : 0.0; }
    double avgDwell() const { return count ? double(sumDwell) / count : 0.0; }
    double sdDwell() const {
        if (count < 2) return 0.0;
        double m = avgDwell();
        double v = double(sumDwellSq) / count - m * m;
        return v > 0 ? std::sqrt(v) : 0.0;
    }
};

} // namespace neu::bank::entity
