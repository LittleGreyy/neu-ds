#pragma once
// =============================================================================
// entity/Enums.h —— 实体层 · 四个业务枚举
// -----------------------------------------------------------------------------
// 【为什么要用 enum class】
//   C 语言里的 enum 会把名字泄漏到外面（直接写 Special 就能用），而且能随便
//   和 int 互相赋值。enum class 是「加强版枚举」：
//     · 必须写全名：ServiceType::Special
//     · 不能偷偷当 int 用，要转就写 (int)
//   这样就不会出现「把业务类型当成窗口编号传进去」这种低级错误。
//
// 【数值必须和数据库对上】
//   General = 0 / Special = 1 这些数字会直接存进数据库的 TINYINT 列。
//   如果这里改了，数据库里的旧数据就全读错了，所以不许随便改。
// =============================================================================

namespace neu {
namespace bank {
namespace entity {

// 业务类型：普通 / 特殊
enum class ServiceType {
    General = 0,
    Special = 1
};

// 客户状态：等待中 / 办理中 / 已办结 / 已放弃
enum class CustomerState {
    Waiting = 0,
    Serving = 1,
    Done = 2,
    Abandoned = 3
};

// 事件类型：到达 / 离开 / 派号（叫到窗口）
enum class EventKind {
    Arrive = 0,
    Depart = 1,
    Dispatch = 2
};

// 窗口类型：普通窗口 / 特殊窗口
enum class WindowType {
    General = 0,
    Special = 1
};

// -----------------------------------------------------------------------------
// 业务类型的中文名 / 英文名 / 数据库码值。
// 都是 inline 函数：写在头文件里，多个 .cpp 同时 include 也不会重复定义。
// -----------------------------------------------------------------------------
inline const char* typeName(ServiceType t) {
    if (t == ServiceType::Special) return "特殊业务";
    return "一般业务";
}

inline int typeCode(ServiceType t) {
    if (t == ServiceType::Special) return 1;
    return 0;
}

inline const char* typeFullName(ServiceType t) {
    if (t == ServiceType::Special) return "特殊业务(Special)";
    return "一般业务(General)";
}

} // entity
} // bank
} // neu