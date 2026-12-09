#include "service/SimulationRunService.h"

#include "dao/CustomerDao.h"
#include "dao/EventDao.h"
#include "dao/InputRecordDao.h"
#include "dao/QueueSampleDao.h"
#include "dao/SimulationResultDao.h"
#include "dao/WindowDao.h"
#include "service/BankService.h"

namespace neu::bank::service {

int SimulationRunService::runAndPersist(
        const entity::SimulationConfig& cfg,
        const std::vector<entity::InputRecord>& records) {
    BankService bank(cfg);
    bank.loadRecords(records);
    entity::SimulationResult result = bank.run();

    // TODO(乙)：runId 由 simulation_result 自增主键返回；此处按 1 演示
    int runId = 1;
    result.id = runId;

    dao::SimulationResultDao resultDao;
    dao::InputRecordDao inputDao;
    dao::CustomerDao customerDao;
    dao::EventDao eventDao;
    dao::QueueSampleDao sampleDao;
    dao::WindowDao windowDao;

    resultDao.insert(result);
    inputDao.batchInsert(records, runId);
    for (auto& c : result.customers) { c.runId = runId; customerDao.insert(c); }
    for (auto& e : result.eventLog)  { e.runId = runId; eventDao.insert(e); }
    for (auto& q : result.queueTimeline) { q.runId = runId; sampleDao.insert(q); }
    return runId;
}

} // namespace neu::bank::service
