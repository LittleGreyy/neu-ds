// Customer.h —— 客户实体（一次到店服务的完整生命周期记录）
#pragma once

#include <string>

#include "bank/Types.h"

namespace bank {

// 客户状态机：Arriving -> Waiting -> Serving -> Finished
// （未取到号的客户在营业终止后仍会继续被服务，故正常流程不存在 Abandoned；
//  若启用“取消取号”扩展功能才会出现 Abandoned。）
enum class CustomerState { Waiting = 0, Serving = 1, Finished = 2 };

struct Customer {
    int id = 0;                // 内部自增主键，1 起
    std::string ticket;        // 取号机票号：G001 / S001
    ServiceType type = ServiceType::General;
    double arriveTime = 0.0;   // 到达门口取号的时刻
    double startTime = -1.0;   // 开始办理时刻（窗口叫号瞬间）
    double endTime = -1.0;     // 办理结束离开时刻
    int windowId = -1;         // 受理窗口编号（1 起）
    double plannedDuration = 0.0; // 计划办理时长（分钟）
    CustomerState state = CustomerState::Waiting;

    bool served() const { return state == CustomerState::Finished; }

    // 等待时长 = 叫号时刻 - 到达时刻。
    // 刻意不依赖 state：客户“刚开始办理”的那一刻也要能算等候时间（叫号日志里要用），
    // 此时状态还是 Serving 而 endTime 尚未确定。
    double waitTime() const { return startTime >= 0 ? startTime - arriveTime : -1.0; }

    // 逗留时长 = 离开时刻 - 到达时刻（含排队 + 办理），未办结时无意义
    double dwellTime() const {
        return (startTime >= 0 && endTime >= 0) ? endTime - arriveTime : -1.0;
    }
};

} // namespace bank
