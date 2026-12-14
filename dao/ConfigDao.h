#pragma once
// 操作实体层 · 甲 · 对应表 `simulation_config`
// findLatest() 配置快照；toRow/fromRow 只做「驼峰字段 ↔ 下划线列名」的值转换，不含 SQL
#include <optional>
#include <string>
#include <vector>
#include "common/TextUtil.h"
#include "dao/BaseDaoImpl.h"
#include "entity/SimulationConfig.h"

namespace neu::bank::dao {

class ConfigDao : public BaseDaoImpl<entity::SimulationConfig> {
public:
    ConfigDao() : BaseDaoImpl("simulation_config") {}

    std::optional<entity::SimulationConfig> findLatest() const {
        if (this->rows_.empty()) return std::nullopt;
        return this->rows_.back();
    }

    // 实体 → 一行（列名对应 sql/schema.sql 里的 simulation_config）
    static Row toRow(const entity::SimulationConfig& e) {
        Row row;
        row["id"] = std::to_string(e.id);
        row["window_count"] = std::to_string(e.windowCount);
        row["special_window_count"] = std::to_string(e.specialWindowCount);
        row["open_minute"] = std::to_string(e.openMinute);
        row["close_minute"] = std::to_string(e.closeMinute);
        row["general_min"] = std::to_string(e.limits.generalMin);
        row["general_max"] = std::to_string(e.limits.generalMax);
        row["special_min"] = std::to_string(e.limits.specialMin);
        row["special_max"] = std::to_string(e.limits.specialMax);
        row["general_arrival_mean"] = std::to_string(e.generalArrivalMean);
        row["special_arrival_mean"] = std::to_string(e.specialArrivalMean);
        row["seed"] = std::to_string(e.seed);
        row["serve_until_empty"] = e.serveUntilEmpty ? "1" : "0";
        return row;
    }

    // 一行 → 实体（缺列就保留默认值）
    static entity::SimulationConfig fromRow(const Row& row) {
        entity::SimulationConfig e;
        e.id = readInt(row, "id", e.id);
        e.windowCount = readInt(row, "window_count", e.windowCount);
        e.specialWindowCount = readInt(row, "special_window_count", e.specialWindowCount);
        e.openMinute = readInt(row, "open_minute", e.openMinute);
        e.closeMinute = readInt(row, "close_minute", e.closeMinute);
        e.limits.generalMin = readInt(row, "general_min", e.limits.generalMin);
        e.limits.generalMax = readInt(row, "general_max", e.limits.generalMax);
        e.limits.specialMin = readInt(row, "special_min", e.limits.specialMin);
        e.limits.specialMax = readInt(row, "special_max", e.limits.specialMax);
        e.generalArrivalMean = readDouble(row, "general_arrival_mean", e.generalArrivalMean);
        e.specialArrivalMean = readDouble(row, "special_arrival_mean", e.specialArrivalMean);
        e.seed = static_cast<std::uint32_t>(readInt(row, "seed", static_cast<int>(e.seed)));
        e.serveUntilEmpty = readInt(row, "serve_until_empty", e.serveUntilEmpty ? 1 : 0) != 0;
        return e;
    }

protected:
    int idOf(const entity::SimulationConfig& e) const override { return e.id; }

private:
    static int readInt(const Row& row, const std::string& key, int defaultValue) {
        Row::const_iterator it = row.find(key);
        if (it == row.end()) return defaultValue;
        int value = defaultValue;
        common::parseInt(it->second, value);
        return value;
    }

    static double readDouble(const Row& row, const std::string& key, double defaultValue) {
        Row::const_iterator it = row.find(key);
        if (it == row.end()) return defaultValue;
        double value = defaultValue;
        common::parseDouble(it->second, value);
        return value;
    }
};

} // namespace neu::bank::dao
