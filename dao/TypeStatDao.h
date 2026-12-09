#pragma once
// 操作实体层 · 丙 · 对应表 `type_stat`
// 三类口径分别落库
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/TypeStat.h"

namespace neu::bank::dao {

class TypeStatDao : public BaseDaoImpl<entity::TypeStat> {
public:
    TypeStatDao() : BaseDaoImpl("type_stat") {}
    std::vector<entity::TypeStat> findTopByDwell(int runId, std::size_t n) const {
        auto v = this->findByRunId(runId);
        std::sort(v.begin(), v.end(), [](const entity::TypeStat& a, const entity::TypeStat& b) {
            return a.avgDwell() > b.avgDwell();
        });
        if (v.size() > n) v.resize(n);
        return v;
    }
protected:
    int idOf(const entity::TypeStat& e) const override { return e.id; }
};

} // namespace neu::bank::dao
