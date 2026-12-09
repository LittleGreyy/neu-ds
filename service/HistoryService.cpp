#include "service/HistoryService.h"

#include <algorithm>
#include "dao/CustomerDao.h"
#include "dao/HistoryCorrectionDao.h"

namespace neu::bank::service {

std::optional<entity::Customer> HistoryService::findByTicket(int ticket) const {
    dao::CustomerDao dao;   // TODO(丙)：接入持久化的 CustomerDao 实例
    return dao.findByTicket(ticket);
}
std::optional<entity::Customer> HistoryService::findById(int id) const {
    dao::CustomerDao dao;
    return dao.findById(id);
}
std::vector<entity::Customer> HistoryService::findByType(entity::ServiceType type) const {
    dao::CustomerDao dao;
    auto all = dao.findAll();
    all.erase(std::remove_if(all.begin(), all.end(),
                             [type](const entity::Customer& c) { return c.type != type || c.isDeleted; }),
              all.end());
    return all;
}
std::vector<entity::Customer> HistoryService::findByWindow(int windowId) const {
    dao::CustomerDao dao;
    auto all = dao.findAll();
    all.erase(std::remove_if(all.begin(), all.end(),
                             [windowId](const entity::Customer& c) { return c.windowId != windowId; }),
              all.end());
    return all;
}
std::vector<entity::Customer> HistoryService::topByDwell(int n) const {
    dao::CustomerDao dao;
    auto all = dao.findAll();
    std::sort(all.begin(), all.end(), [](const entity::Customer& a, const entity::Customer& b) {
        return a.dwellTime() > b.dwellTime();
    });
    if (n >= 0 && all.size() > static_cast<std::size_t>(n)) all.resize(n);
    return all;
}
std::vector<entity::Customer> HistoryService::pending() const {
    dao::CustomerDao dao;
    auto all = dao.findAll();
    all.erase(std::remove_if(all.begin(), all.end(),
                             [](const entity::Customer& c) { return c.served() || c.isDeleted; }),
              all.end());
    return all;
}

void HistoryService::logCorrection(int ticket, const std::string& field,
                                   const std::string& oldV, const std::string& newV,
                                   const std::string& reason) {
    entity::HistoryCorrection h;
    h.ticket = ticket; h.field = field; h.oldValue = oldV;
    h.newValue = newV; h.reason = reason; h.opTime = "now";
    corrections_.push_back(h);
    dao::HistoryCorrectionDao dao;
    dao.insert(h);
}

bool HistoryService::correctDwell(int ticket, int newDwell, const std::string& reason) {
    dao::CustomerDao dao;                        // 唯一跨切片 DAO 调用点（乙冻结的接口）
    auto old = dao.findByTicket(ticket);
    if (!old) return false;
    logCorrection(ticket, "duration", std::to_string(old->plannedDuration),
                  std::to_string(newDwell), reason);
    return dao.updateDwell(ticket, newDwell);
}
bool HistoryService::relabelType(int ticket, entity::ServiceType type, const std::string& reason) {
    dao::CustomerDao dao;
    auto old = dao.findByTicket(ticket);
    if (!old) return false;
    logCorrection(ticket, "type", std::to_string(static_cast<int>(old->type)),
                  std::to_string(static_cast<int>(type)), reason);
    return dao.relabelType(ticket, type);
}
bool HistoryService::removeRecord(int ticket, const std::string& reason) {
    dao::CustomerDao dao;
    if (!dao.findByTicket(ticket)) return false;
    logCorrection(ticket, "is_deleted", "0", "1", reason);
    return dao.logicDelete(ticket);
}

} // namespace neu::bank::service
