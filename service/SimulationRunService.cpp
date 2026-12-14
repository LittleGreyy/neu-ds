#include "service/SimulationRunService.h"

#include <string>

#include "dao/CustomerDao.h"
#include "dao/EventDao.h"
#include "dao/InputRecordDao.h"
#include "dao/QueueSampleDao.h"
#include "dao/SimulationResultDao.h"
#include "dao/WindowDao.h"
#include "service/BankService.h"

namespace neu {
namespace bank {
namespace service {

// -----------------------------------------------------------------------------
// 流程：
//   ① 跑仿真，拿到 result
//   ② 先插 simulation_result，拿到自增 runId
//   ③ 把 runId 盖到所有明细上，再批量写
//   ④ 返回 runId
//
// 为什么第 ② 步必须先做：batchInsert 需要 runId 做外键关联，
// 没有 runId 就成了一堆孤儿数据。
// -----------------------------------------------------------------------------
int SimulationRunService::runAndPersist(const entity::SimulationConfig& cfg,
                                        const std::vector<entity::InputRecord>& records) {
    // ---- ① 跑仿真 ----
    BankService bank(cfg);
    bank.loadRecords(records);
    entity::SimulationResult result = bank.run();

    result.configId = cfg.id;
    result.inputDescription = "InputRecord 列表";

    // ---- ② 结果头先入库，拿 runId ----
    dao::SimulationResultDao resultDao;
    int runId = resultDao.insert(result);

    if (runId <= 0) {
        // 内存后端理论上不会失败；MySQL 写失败才走这里
        return 0;
    }
    result.id = runId;

    // ---- ③ 明细批量写 ----
    dao::InputRecordDao inputDao;
    inputDao.batchInsert(records, runId);

    dao::CustomerDao customerDao;
    customerDao.batchInsert(result.customers, runId);

    dao::EventDao eventDao;
    eventDao.batchInsert(result.eventLog, runId);

    dao::QueueSampleDao sampleDao;
    sampleDao.batchInsert(result.queueTimeline, runId);

    // 窗口只有几个，逐条插即可
    dao::WindowDao windowDao;
    for (int i = 0; i < (int)result.windows.size(); i++) {
        entity::Window w;
        w.runId = runId;
        w.specialCapable = result.windows[i].specialCapable;
        w.type = w.specialCapable ? entity::WindowType::Special : entity::WindowType::General;
        w.servedGeneral = result.windows[i].servedGeneral;
        w.servedSpecial = result.windows[i].servedSpecial;
        w.borrowedForGeneral = result.windows[i].borrowedForGeneral;
        w.busyMinutes = result.windows[i].busyMinutes;
        windowDao.insert(w);
    }

    return runId;
}

} // service
} // bank
} // neu