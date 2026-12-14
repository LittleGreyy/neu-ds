#pragma once
// =============================================================================
// dao/TypeStatDao.h —— 操作 type_stat 表（三类客户的统计）
// -----------------------------------------------------------------------------
// 一次仿真写三行：category = general / special / all。
// 行里存的是「累加值」（人数、等待总和、逗留平方和……），
// 平均数和标准差是读出来之后再算的 —— 这样既能算平均，也能算标准差，
// 只存平均数的话标准差就永远算不出来了。
// =============================================================================

#include <string>
#include <vector>

#include "dao/BaseDaoImpl.h"
#include "entity/TypeStat.h"

namespace neu {
namespace bank {
namespace dao {

class TypeStatDao : public BaseDaoImpl<entity::TypeStat> {
public:
    TypeStatDao() : BaseDaoImpl("type_stat") {}

    // 一次保存三行，返回成功写入的行数（0~3）
    int saveOfReport(const entity::TypeStat& general,
                     const entity::TypeStat& special,
                     const entity::TypeStat& all) {
        int n = 0;
        if (this->insert(general) != 0) n = n + 1;
        if (this->insert(special) != 0) n = n + 1;
        if (this->insert(all) != 0) n = n + 1;
        return n;
    }

    // 按平均逗留降序取前 n 组（排行榜）
    std::vector<entity::TypeStat> findTopByDwell(int runId, int n) const {
        std::vector<entity::TypeStat> v = this->findByRunId(runId);

        // 手写插入排序：数据只有 3 行，不值得用 std::sort
        for (int i = 1; i < (int)v.size(); i++) {
            entity::TypeStat key = v[i];
            int j = i - 1;
            while (j >= 0 && v[j].avgDwell() < key.avgDwell()) {
                v[j + 1] = v[j];
                j = j - 1;
            }
            v[j + 1] = key;
        }

        if ((int)v.size() > n) {
            v.resize(n);
        }
        return v;
    }

protected:
    int idOf(const entity::TypeStat& e) const { return e.id; }
    void assignId(entity::TypeStat& e, int id) const { e.id = id; }

    Columns toRow(const entity::TypeStat& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        // category 是字符串，必须用 quote() 加引号并转义
        cols.push_back(std::make_pair(std::string("category"), quote(e.category)));
        cols.push_back(std::make_pair(std::string("count"), std::to_string(e.count)));
        cols.push_back(std::make_pair(std::string("sum_wait"), std::to_string(e.sumWait)));
        cols.push_back(std::make_pair(std::string("sum_dwell"), std::to_string(e.sumDwell)));
        cols.push_back(std::make_pair(std::string("sum_dwell_sq"), std::to_string(e.sumDwellSq)));
        cols.push_back(std::make_pair(std::string("max_wait"), std::to_string(e.maxWait)));
        cols.push_back(std::make_pair(std::string("max_dwell"), std::to_string(e.maxDwell)));
        cols.push_back(std::make_pair(std::string("min_dwell"), std::to_string(e.minDwell)));
        return cols;
    }

    entity::TypeStat fromRow(const Row& r) const {
        entity::TypeStat e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.category = getS(r, "category", "all");
        e.count = getI(r, "count");
        e.sumWait = getL(r, "sum_wait");
        e.sumDwell = getL(r, "sum_dwell");
        e.sumDwellSq = getL(r, "sum_dwell_sq");
        e.maxWait = getI(r, "max_wait");
        e.maxDwell = getI(r, "max_dwell");
        e.minDwell = getI(r, "min_dwell");
        return e;
    }
};

} // dao
} // bank
} // neu