#pragma once
// 实体层 · 枚举（随所属实体归属：ServiceType→甲，其余→乙）
namespace neu::bank::entity {

enum class ServiceType { General = 0, Special = 1 };
enum class CustomerState { Waiting = 0, Serving = 1, Done = 2, Abandoned = 3 };
enum class EventKind { Arrive = 0, Depart = 1, Dispatch = 2 };
enum class WindowType { General = 0, Special = 1 };

// 甲：ServiceType 的静态方法（设计文档 §1.3）
inline const char* typeName(ServiceType t) { return t == ServiceType::Special ? "特殊业务" : "一般业务"; }
inline int typeCode(ServiceType t) { return t == ServiceType::Special ? 1 : 0; }
inline const char* typeFullName(ServiceType t) {
    return t == ServiceType::Special ? "特殊业务(Special)" : "一般业务(General)";
}

} // namespace neu::bank::entity
