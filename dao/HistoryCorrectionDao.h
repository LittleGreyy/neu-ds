#pragma once
// 操作实体层 · 丙 · 对应表 `history_correction`
// listCorrections 修正流水
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/HistoryCorrection.h"

namespace neu::bank::dao {

class HistoryCorrectionDao : public BaseDaoImpl<entity::HistoryCorrection> {
public:
    HistoryCorrectionDao() : BaseDaoImpl("history_correction") {}
    std::vector<entity::HistoryCorrection> listCorrections(int runId) const {
        return this->findByRunId(runId);
    }
protected:
    int idOf(const entity::HistoryCorrection& e) const override { return e.id; }
};

} // namespace neu::bank::dao
