#pragma once
// =============================================================================
// dao/WindowDao.h —— 操作 `window` 表（窗口运行快照）
// -----------------------------------------------------------------------------
// 注意表名 window 是 MySQL 8.0 的保留字（窗口函数那个 window），
// 必须加反引号。BaseDaoImpl::ident 已经统一处理，这里不用管。
//
// 表里只存「跑完之后的结果」（办了几个、忙了多少分钟），
// 不存 current / startTime 这些运行中的临时状态 —— 那些存了也没意义。
// =============================================================================

#include <string>

#include "dao/BaseDaoImpl.h"
#include "entity/Window.h"

namespace neu {
namespace bank {
namespace dao {

class WindowDao : public BaseDaoImpl<entity::Window> {
public:
    WindowDao() : BaseDaoImpl("window") {}

protected:
    int idOf(const entity::Window& e) const { return e.id; }
    void assignId(entity::Window& e, int id) const { e.id = id; }

    Columns toRow(const entity::Window& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("special_capable"), e.specialCapable ? "1" : "0"));
        cols.push_back(std::make_pair(std::string("served_general"), std::to_string(e.servedGeneral)));
        cols.push_back(std::make_pair(std::string("served_special"), std::to_string(e.servedSpecial)));
        cols.push_back(std::make_pair(std::string("borrowed_for_general"), std::to_string(e.borrowedForGeneral)));
        cols.push_back(std::make_pair(std::string("busy_minutes"), std::to_string(e.busyMinutes)));
        return cols;
    }

    entity::Window fromRow(const Row& r) const {
        entity::Window e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.specialCapable = getB(r, "special_capable");
        e.type = e.specialCapable ? entity::WindowType::Special : entity::WindowType::General;
        e.servedGeneral = getI(r, "served_general");
        e.servedSpecial = getI(r, "served_special");
        e.borrowedForGeneral = getI(r, "borrowed_for_general");
        e.busyMinutes = getI(r, "busy_minutes");
        return e;
    }
};

} // dao
} // bank
} // neu