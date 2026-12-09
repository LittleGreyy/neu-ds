#pragma once

#include <cstdint>

namespace bank {

// 课题要求原文：每个一般业务不超过 5 分钟，每个特殊业务不超过 15 分钟
constexpr int kGeneralServiceLimit = 5;
constexpr int kSpecialServiceLimit = 15;

enum class BusinessType { General, Special };
enum class CustomerState { Waiting, Serving, Done, Abandoned };
enum class WindowType { General, Special };

struct Customer {
    int id = 0;                 // 取号
    int arriveTime = 0;         // 相对营业开始的分钟
    BusinessType type = BusinessType::General;
    int serviceTime = 0;        // 预计办理时长（分钟）
    int windowId = -1;          // 办理窗口，-1 表示未分配
    int startTime = -1;         // 开始办理时刻
    int leaveTime = -1;         // 离开时刻
    CustomerState state = CustomerState::Waiting;

    // 课题要求 (3) 统计的是逗留时间：离开 - 到达，含等待 + 办理
    int stayTime() const { return leaveTime >= 0 ? leaveTime - arriveTime : -1; }
    // 等待时间：开始办理 - 到达。不要拿它当逗留时间用
    int waitTime() const { return startTime >= 0 ? startTime - arriveTime : -1; }
};

struct Window {
    int id = 0;
    WindowType type = WindowType::General;
    bool busy = false;
    int busyUntil = 0;          // 当前业务办完的时刻
    int currentCustomer = -1;
    int servedCount = 0;        // 办理人数
    int busyMinutes = 0;        // 占用分钟数，用于利用率统计

    // 课题要求 (4)：特殊业务窗口空闲时可办理一般业务。
    // 一般业务所有窗口都能办；特殊业务只有特殊窗口能办。
    bool canServe(BusinessType t) const {
        if (t == BusinessType::Special) return type == WindowType::Special;
        return true;
    }
};

// 全局唯一配置，由乙集中维护，禁止三人各写一份
struct Config {
    int windowCount = 4;
    int specialWindowCount = 1;      // 其中特殊业务窗口数量
    int openMinutes = 480;           // 营业时长（分钟）
    int generalLimit = kGeneralServiceLimit;
    int specialLimit = kSpecialServiceLimit;
    unsigned seed = 20261209;        // 固定种子，保证实验可复现
};

} // namespace bank
