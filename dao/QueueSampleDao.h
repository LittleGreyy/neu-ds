#pragma once
// 操作实体层 · 乙 · 对应表 `queue_sample`
// batchInsert 队长采样
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/QueueSample.h"

namespace neu::bank::dao {

class QueueSampleDao : public BaseDaoImpl<entity::QueueSample> {
public:
    QueueSampleDao() : BaseDaoImpl("queue_sample") {}

protected:
    int idOf(const entity::QueueSample& e) const override { return e.id; }
};

} // namespace neu::bank::dao
