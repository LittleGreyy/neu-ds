#pragma once
// 操作实体层 · 甲 · 对应表 `input_record`
// batchInsert 一次写入大量来客
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/InputRecord.h"

namespace neu::bank::dao {

class InputRecordDao : public BaseDaoImpl<entity::InputRecord> {
public:
    InputRecordDao() : BaseDaoImpl("input_record") {}

protected:
    int idOf(const entity::InputRecord& e) const override { return e.id; }
};

} // namespace neu::bank::dao
