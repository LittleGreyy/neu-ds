#include "bank/History.h"

#include <algorithm>
#include <cmath>

#include "bank/SortedList.h"

namespace bank {

void History::reloadIndex() {
    hasData_ = !result_.customers.empty();
}

Customer* History::findByTicket(const std::string& ticket) {
    if (ticket.empty()) return nullptr;
    for (Customer& c : result_.customers) {
        if (c.ticket == ticket) return &c;
    }
    return nullptr;
}

Customer* History::findById(int id) {
    for (Customer& c : result_.customers) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

std::vector<Customer*> History::findByType(ServiceType type) {
    std::vector<Customer*> out;
    for (Customer& c : result_.customers) {
        if (c.type == type) out.push_back(&c);
    }
    return out;
}

std::vector<Customer*> History::findByWindow(int windowId) {
    std::vector<Customer*> out;
    for (Customer& c : result_.customers) {
        if (c.windowId == windowId) out.push_back(&c);
    }
    return out;
}

// 用有序链表维护 Top-K：插入即有序，插入 K+1 条后立刻截断，
// 空间 O(K)、时间 O(N·K)，比全量排序 O(N log N) 更省内存。
std::vector<Customer*> History::topByDwell(int k) {
    std::vector<Customer*> out;
    if (k <= 0) return out;

    SortedList<Customer*> list;
    auto less = [](Customer* a, Customer* b) { return a->dwellTime() > b->dwellTime(); };
    for (Customer& c : result_.customers) {
        if (!c.served()) continue;
        list.insert(&c, less);
        list.truncate(static_cast<std::size_t>(k));
    }
    list.forEach([&out](Customer* c) { out.push_back(c); });
    return out;
}

std::vector<Customer*> History::pending() {
    std::vector<Customer*> out;
    for (Customer& c : result_.customers) {
        if (!c.served()) out.push_back(&c);
    }
    return out;
}

// ---------------------------------------------------------------------------
bool History::correctDwell(const std::string& ticket, double newDwellMinutes, std::string* msg) {
    Customer* c = findByTicket(ticket);
    if (c == nullptr) {
        if (msg) *msg = "未找到票号 " + ticket;
        return false;
    }
    if (newDwellMinutes <= 0) {
        if (msg) *msg = "逗留时间必须为正";
        return false;
    }
    if (c->startTime < 0) {
        if (msg) *msg = "该客户尚未被叫号，无法修正服务时长";
        return false;
    }
    double servicePart = newDwellMinutes - (c->startTime - c->arriveTime);
    if (servicePart <= 0) {
        if (msg) *msg = "新逗留时间小于其等候时间（" +
                        std::to_string(c->startTime - c->arriveTime).substr(0, 5) + " 分钟）";
        return false;
    }
    c->endTime = c->arriveTime + newDwellMinutes;
    c->plannedDuration = servicePart;
    if (msg) *msg = "已修正 " + ticket + " 的离店时刻为 " + std::to_string(c->endTime);
    return true;
}

bool History::relabelType(const std::string& ticket, ServiceType newType, std::string* msg) {
    Customer* c = findByTicket(ticket);
    if (c == nullptr) {
        if (msg) *msg = "未找到票号 " + ticket;
        return false;
    }
    if (c->type == newType) {
        if (msg) *msg = "业务类别未发生变化";
        return false;
    }
    c->type = newType;
    if (msg) *msg = "已把 " + ticket + " 更正为" + typeFullName(newType);
    return true;
}

bool History::removeRecord(const std::string& ticket, std::string* msg) {
    for (std::size_t i = 0; i < result_.customers.size(); ++i) {
        if (result_.customers[i].ticket == ticket) {
            result_.customers.erase(result_.customers.begin() + static_cast<long>(i));
            if (msg) *msg = "已删除记录 " + ticket;
            return true;
        }
    }
    if (msg) *msg = "未找到票号 " + ticket;
    return false;
}

} // namespace bank
