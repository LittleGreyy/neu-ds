#pragma once
// =============================================================================
// service/HistoryService.h —— 历史查询与人工修正
// -----------------------------------------------------------------------------
// 两个能力：
//   ① 查：按票号 / 按类型 / 按窗口 / 等待最久的几个 / 还没办完的
//   ② 改：改办理时长、改业务类型、作废一条记录
//
// 【最重要的一条设计：Dao 必须从外面传进来】
//   如果在方法里写 `dao::CustomerDao dao;`，那就是新建了一个 Dao，
//   它的 rows_ 是空的 —— 查什么都是空，改也改不到真正的数据。
//   所以本类的构造参数是两个 Dao 引用，由 main 创建好再传进来。
//   （引用 = 只借用，不拥有，所以要保证 Dao 活得比本对象久）
// =============================================================================

#include <optional>
#include <string>
#include <vector>

#include "entity/Customer.h"
#include "entity/HistoryCorrection.h"

namespace neu {
namespace bank {

namespace dao {
class CustomerDao;
class HistoryCorrectionDao;
}

namespace service {

class HistoryService {
public:
    HistoryService(dao::CustomerDao& customers, dao::HistoryCorrectionDao& corrections);

    // ---- 查询 ----
    std::optional<entity::Customer> findByTicket(int ticket) const;
    std::vector<entity::Customer> findByType(entity::ServiceType type) const;
    std::vector<entity::Customer> findByWindow(int windowId) const;

    // 逗留时间最长的前 n 个（降序）
    std::vector<entity::Customer> topByDwell(int n) const;

    // 还没办完的（等待中 + 正在办理）
    std::vector<entity::Customer> pending() const;

    // ---- 人工修正（每次都会往审计表写一条） ----
    bool correctDwell(int ticket, int newDwell, const std::string& reason);
    bool relabelType(int ticket, entity::ServiceType type, const std::string& reason);
    bool removeRecord(int ticket, const std::string& reason);

    // 本次运行期间产生的修改流水
    const std::vector<entity::HistoryCorrection>& corrections() const { return corrections_; }

    // 最近一次失败的原因
    const std::string& lastError() const { return lastError_; }

    // 写一条审计流水（公开的，方便测试或外部操作调用）
    void logCorrection(int runId, int ticket, const std::string& field,
                       const std::string& oldValue, const std::string& newValue,
                       const std::string& reason);

private:
    dao::CustomerDao& customers_;
    dao::HistoryCorrectionDao& correctionDao_;
    std::vector<entity::HistoryCorrection> corrections_;
    std::string lastError_;
};

} // service
} // bank
} // neu