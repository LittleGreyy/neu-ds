#pragma once
// 操作实体层 · 乙 · 对应表 `event`
// batchInsert 事件日志
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/Event.h"

namespace neu::bank::dao {

class EventDao : public BaseDaoImpl<entity::Event> {
public:
    EventDao() : BaseDaoImpl("event") {}

protected:
    int idOf(const entity::Event& e) const override { return e.id; }
};

} // namespace neu::bank::dao
