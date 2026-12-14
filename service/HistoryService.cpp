#include "service/HistoryService.h"

#include <ctime>     // time, localtime, strftime

#include "dao/CustomerDao.h"
#include "dao/HistoryCorrectionDao.h"

namespace neu {
namespace bank {
namespace service {

// -----------------------------------------------------------------------------
// 当前时间的文本形式："2026-12-14 10:03:21"
// 用 C 的 time / localtime / strftime，不依赖任何 C++11 的 chrono。
// -----------------------------------------------------------------------------
static std::string nowText() {
    time_t t = time(NULL);
    struct tm* p = localtime(&t);
    if (p == NULL) return std::string("1970-01-01 00:00:00");

    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", p);
    return std::string(buf);
}

HistoryService::HistoryService(dao::CustomerDao& customers,
                               dao::HistoryCorrectionDao& corrections)
    : customers_(customers), correctionDao_(corrections) {
    // 成员初始化列表在这里只是为了写引用成员（引用必须一开始就绑好），
    // 别的成员都是默认值，不需要写。
}

// =============================================================================
// 查询
// =============================================================================
std::optional<entity::Customer> HistoryService::findByTicket(int ticket) const {
    return customers_.findByTicket(ticket);
}

std::vector<entity::Customer> HistoryService::findByType(entity::ServiceType type) const {
    std::vector<entity::Customer> all = customers_.findAll();
    std::vector<entity::Customer> out;

    for (int i = 0; i < (int)all.size(); i++) {
        if (all[i].isDeleted) continue;
        if (all[i].type != type) continue;
        out.push_back(all[i]);
    }
    return out;
}

std::vector<entity::Customer> HistoryService::findByWindow(int windowId) const {
    std::vector<entity::Customer> all = customers_.findAll();
    std::vector<entity::Customer> out;

    for (int i = 0; i < (int)all.size(); i++) {
        if (all[i].isDeleted) continue;
        if (all[i].windowId != windowId) continue;
        out.push_back(all[i]);
    }
    return out;
}

// -----------------------------------------------------------------------------
// 逗留最长的前 n 个：先收集，再插入排序（降序），最后截断
// -----------------------------------------------------------------------------
std::vector<entity::Customer> HistoryService::topByDwell(int n) const {
    std::vector<entity::Customer> all = customers_.findAll();
    std::vector<entity::Customer> list;

    for (int i = 0; i < (int)all.size(); i++) {
        if (all[i].isDeleted) continue;
        if (all[i].dwellTime() <= 0) continue;     // 没办完的不参与排名
        list.push_back(all[i]);
    }

    for (int i = 1; i < (int)list.size(); i++) {
        entity::Customer key = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].dwellTime() < key.dwellTime()) {
            list[j + 1] = list[j];
            j = j - 1;
        }
        list[j + 1] = key;
    }

    if (n < 0) n = 0;
    if ((int)list.size() > n) {
        list.resize(n);
    }
    return list;
}

std::vector<entity::Customer> HistoryService::pending() const {
    std::vector<entity::Customer> all = customers_.findAll();
    std::vector<entity::Customer> out;

    for (int i = 0; i < (int)all.size(); i++) {
        if (all[i].isDeleted) continue;
        if (all[i].state == entity::CustomerState::Done) continue;
        out.push_back(all[i]);
    }
    return out;
}

// =============================================================================
// 修改流水
// =============================================================================
void HistoryService::logCorrection(int runId, int ticket, const std::string& field,
                                   const std::string& oldValue, const std::string& newValue,
                                   const std::string& reason) {
    entity::HistoryCorrection row;
    row.runId = runId;
    row.ticket = ticket;
    row.field = field;
    row.oldValue = oldValue;
    row.newValue = newValue;
    row.reason = reason;
    row.opTime = nowText();

    int id = correctionDao_.insert(row);
    if (id != 0) {
        row.id = id;
        corrections_.push_back(row);     // 内存里也留一份，方便马上打印
    }
}

// =============================================================================
// 人工修正
//   每一步都是：查旧值 → 改 → 记流水。
//   旧值必须真的取出来存进审计表，否则以后没人知道改之前是什么。
// =============================================================================
bool HistoryService::correctDwell(int ticket, int newDwell, const std::string& reason) {
    std::optional<entity::Customer> found = customers_.findByTicket(ticket);
    if (!found.has_value()) {
        lastError_ = "票号不存在或已被删除";
        return false;
    }

    entity::Customer old = found.value();

    if (customers_.updateDwell(ticket, newDwell) == false) {
        lastError_ = "修改办理时长失败";
        return false;
    }

    logCorrection(old.runId, ticket, "plannedDuration",
                  std::to_string(old.plannedDuration), std::to_string(newDwell), reason);
    return true;
}

bool HistoryService::relabelType(int ticket, entity::ServiceType type, const std::string& reason) {
    std::optional<entity::Customer> found = customers_.findByTicket(ticket);
    if (!found.has_value()) {
        lastError_ = "票号不存在或已被删除";
        return false;
    }

    entity::Customer old = found.value();

    if (customers_.relabelType(ticket, type) == false) {
        lastError_ = "修改业务类型失败";
        return false;
    }

    std::string oldText = "general";
    if (old.type == entity::ServiceType::Special) oldText = "special";

    std::string newText = "general";
    if (type == entity::ServiceType::Special) newText = "special";

    logCorrection(old.runId, ticket, "type", oldText, newText, reason);
    return true;
}

bool HistoryService::removeRecord(int ticket, const std::string& reason) {
    std::optional<entity::Customer> found = customers_.findByTicket(ticket);
    if (!found.has_value()) {
        lastError_ = "票号不存在或已被删除";
        return false;
    }

    entity::Customer old = found.value();

    if (customers_.logicDelete(ticket) == false) {
        lastError_ = "作废记录失败";
        return false;
    }

    logCorrection(old.runId, ticket, "isDeleted", "0", "1", reason);
    return true;
}

} // service
} // bank
} // neu