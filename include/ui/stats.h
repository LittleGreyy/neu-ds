#pragma once

#include <string>

#include "bank/types.h"

namespace bank {

struct ClassStats {
    int count = 0;
    long long totalStay = 0;
    double avgStay() const { return count ? double(totalStay) / count : 0.0; }
};

// 课题要求 (3)：分类统计一天内客户逗留的平均时间和人数。
// 按 BusinessType 分别统计再给总体；只用 Customer::stayTime()，不要用 waitTime()。
// TODO(丙)：补全 record 与 report 的格式化输出。
class Statistics {
public:
    void record(const Customer& c);          // 只统计 state == Done 的客户
    void reset();
    const ClassStats& of(BusinessType t) const;
    ClassStats overall() const;
    std::string report() const;

private:
    ClassStats general_;
    ClassStats special_;
};

} // namespace bank
