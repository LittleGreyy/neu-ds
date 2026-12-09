// Window.h —— 营业窗口实体
//
// 窗口能力分级：
//   * 普通窗口（specialCapable=false）：只能办理一般业务；
//   * 特殊窗口（specialCapable=true） ：可办理特殊业务；空闲时可按需求(4)
//     临时办理一般业务，但一旦有特殊号在等，必须优先回到本职业务。
#pragma once

#include <string>

#include "bank/Customer.h"
#include "bank/Types.h"

namespace bank {

class Window {
public:
    Window(int id, bool specialCapable)
        : id_(id), specialCapable_(specialCapable) {}

    int id() const { return id_; }
    bool specialCapable() const { return specialCapable_; }
    bool idle() const { return current_ == nullptr; }

    // 窗口能否受理该业务：特殊窗口可受理两类业务，普通窗口仅一般业务。
    bool canServe(ServiceType type) const {
        return type == ServiceType::General || specialCapable_;
    }

    // 当前正在服务的客户（空闲返回 nullptr）。
    Customer* current() const { return current_; }

    // 开始服务：记录开始时刻与计划时长，累加窗口占用统计。
    void assign(Customer* c, double now, double duration) {
        current_ = c;
        startTime_ = now;
        plannedDuration_ = duration;
        busyMinutes_ += duration; // 窗口忙碌时长按“计划-实际”一致的结论累计
        if (c->type == ServiceType::Special) {
            ++servedSpecial_;
        } else {
            ++servedGeneral_;
            if (specialCapable_) ++borrowedForGeneral_; // 特殊窗口办一般业务的次数
        }
    }

    // 结束服务：释放窗口并返回刚才服务的客户。
    Customer* release() {
        Customer* c = current_;
        current_ = nullptr;
        return c;
    }

    double busyMinutes() const { return busyMinutes_; }
    int servedTotal() const { return servedGeneral_ + servedSpecial_; }
    int servedGeneral() const { return servedGeneral_; }
    int servedSpecial() const { return servedSpecial_; }
    int borrowedForGeneral() const { return borrowedForGeneral_; }
    double plannedDurationOfCurrent() const { return plannedDuration_; }
    double currentStartTime() const { return startTime_; }

private:
    int id_ = 0;
    bool specialCapable_ = false;
    Customer* current_ = nullptr;
    double startTime_ = -1.0;
    double plannedDuration_ = 0.0;
    double busyMinutes_ = 0.0;
    int servedGeneral_ = 0;
    int servedSpecial_ = 0;
    int borrowedForGeneral_ = 0;
};

} // namespace bank
