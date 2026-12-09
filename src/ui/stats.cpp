#include "ui/stats.h"

#include <sstream>

// 统计口径已锁定：只用 stayTime()（含等待+办理），不要用 waitTime()。
// TODO(丙): report 的输出格式、查询接口与结果展示。
namespace bank {

void Statistics::record(const Customer& c) {
    if (c.state != CustomerState::Done) return;
    const int stay = c.stayTime();
    if (stay < 0) return;
    ClassStats& s = (c.type == BusinessType::Special) ? special_ : general_;
    ++s.count;
    s.totalStay += stay;
}

void Statistics::reset() {
    general_ = ClassStats{};
    special_ = ClassStats{};
}

const ClassStats& Statistics::of(BusinessType t) const {
    return (t == BusinessType::Special) ? special_ : general_;
}

ClassStats Statistics::overall() const {
    ClassStats s;
    s.count = general_.count + special_.count;
    s.totalStay = general_.totalStay + special_.totalStay;
    return s;
}

std::string Statistics::report() const {
    std::ostringstream os;
    os << "分类统计（逗留时间 = 离开 - 到达）\n";
    os << "一般业务：人数 " << general_.count
       << "，平均逗留 " << general_.avgStay() << " 分钟\n";
    os << "特殊业务：人数 " << special_.count
       << "，平均逗留 " << special_.avgStay() << " 分钟\n";
    os << "总体：人数 " << overall().count
       << "，平均逗留 " << overall().avgStay() << " 分钟\n";
    return os.str();
}

} // namespace bank
