#pragma once
// 操作实体层 · 甲 · 对应表 `input_record`
// batchInsert 一次写入大量来客；toRow/fromRow 只做字段名与值的转换，不含 SQL
#include <optional>
#include <string>
#include <vector>
#include "common/TextUtil.h"
#include "dao/BaseDaoImpl.h"
#include "entity/InputRecord.h"

namespace neu::bank::dao {

class InputRecordDao : public BaseDaoImpl<entity::InputRecord> {
public:
    InputRecordDao() : BaseDaoImpl("input_record") {}

    // 实体 → 一行（列名对应 sql/schema.sql 里的 input_record）
    static Row toRow(const entity::InputRecord& e) {
        Row row;
        row["id"] = std::to_string(e.id);
        row["run_id"] = std::to_string(e.runId);
        row["arrive_time"] = std::to_string(e.arriveTime);
        row["type"] = std::to_string(entity::typeCode(e.type));   // 0 一般 / 1 特殊
        row["duration"] = std::to_string(e.duration);
        row["has_duration"] = e.hasDuration ? "1" : "0";
        return row;
    }

    // 一行 → 实体（缺列就保留默认值）
    static entity::InputRecord fromRow(const Row& row) {
        entity::InputRecord e;
        e.id = readInt(row, "id", e.id);
        e.runId = readInt(row, "run_id", e.runId);
        e.arriveTime = readInt(row, "arrive_time", e.arriveTime);
        e.type = readInt(row, "type", 0) == 1 ? entity::ServiceType::Special
                                              : entity::ServiceType::General;
        e.duration = readInt(row, "duration", e.duration);
        e.hasDuration = readInt(row, "has_duration", 0) != 0;
        return e;
    }

protected:
    int idOf(const entity::InputRecord& e) const override { return e.id; }

private:
    static int readInt(const Row& row, const std::string& key, int defaultValue) {
        Row::const_iterator it = row.find(key);
        if (it == row.end()) return defaultValue;
        int value = defaultValue;
        common::parseInt(it->second, value);
        return value;
    }
};

} // namespace neu::bank::dao
