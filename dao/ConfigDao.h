#pragma once
// =============================================================================
// dao/ConfigDao.h —— 操作 simulation_config 表
// -----------------------------------------------------------------------------
// 配置表很简单：每存一份配置就是一行，取的时候取最后一行（最新的）。
// 表里没有「哪份是当前配置」的标记，用「最后插入的那行」来表示最新，
// 这是最简单也最不容易出错的做法。
// =============================================================================

#include <optional>
#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/SimulationConfig.h"

namespace neu {
namespace bank {
namespace dao {

class ConfigDao : public BaseDaoImpl<entity::SimulationConfig> {
public:
    ConfigDao() : BaseDaoImpl("simulation_config") {}

    // 取最新的一份配置（最后插入的那行）
    std::optional<entity::SimulationConfig> findLatest() const {
        if (rows_.size() == 0) {
            return std::nullopt;
        }
        return rows_[rows_.size() - 1];
    }

protected:
    int idOf(const entity::SimulationConfig& e) const { return e.id; }
    void assignId(entity::SimulationConfig& e, int id) const { e.id = id; }

    // 实体 → 12 列
    Columns toRow(const entity::SimulationConfig& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("window_count"), std::to_string(e.windowCount)));
        cols.push_back(std::make_pair(std::string("special_window_count"), std::to_string(e.specialWindowCount)));
        cols.push_back(std::make_pair(std::string("open_minute"), std::to_string(e.openMinute)));
        cols.push_back(std::make_pair(std::string("close_minute"), std::to_string(e.closeMinute)));
        cols.push_back(std::make_pair(std::string("general_min"), std::to_string(e.limits.generalMin)));
        cols.push_back(std::make_pair(std::string("general_max"), std::to_string(e.limits.generalMax)));
        cols.push_back(std::make_pair(std::string("special_min"), std::to_string(e.limits.specialMin)));
        cols.push_back(std::make_pair(std::string("special_max"), std::to_string(e.limits.specialMax)));
        cols.push_back(std::make_pair(std::string("general_arrival_mean"), std::to_string(e.generalArrivalMean)));
        cols.push_back(std::make_pair(std::string("special_arrival_mean"), std::to_string(e.specialArrivalMean)));
        cols.push_back(std::make_pair(std::string("seed"), std::to_string(e.seed)));
        cols.push_back(std::make_pair(std::string("serve_until_empty"), e.serveUntilEmpty ? "1" : "0"));
        return cols;
    }

    // 一行 → 实体
    entity::SimulationConfig fromRow(const Row& r) const {
        entity::SimulationConfig e;
        e.id = getI(r, "id");
        e.windowCount = getI(r, "window_count");
        e.specialWindowCount = getI(r, "special_window_count");
        e.openMinute = getI(r, "open_minute");
        e.closeMinute = getI(r, "close_minute");
        e.limits.generalMin = getI(r, "general_min");
        e.limits.generalMax = getI(r, "general_max");
        e.limits.specialMin = getI(r, "special_min");
        e.limits.specialMax = getI(r, "special_max");
        e.generalArrivalMean = getD(r, "general_arrival_mean");
        e.specialArrivalMean = getD(r, "special_arrival_mean");
        e.seed = (unsigned int)getL(r, "seed");
        e.serveUntilEmpty = getB(r, "serve_until_empty");
        return e;
    }
};

} // dao
} // bank
} // neu