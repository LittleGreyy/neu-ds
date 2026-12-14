#pragma once
// =============================================================================
// dao/HourBucketDao.h —— 操作 hour_bucket 表（按小时分桶的来客数）
// -----------------------------------------------------------------------------
// 一行一个「小时桶」，一次仿真一般 8~10 行。
// 画折线图横轴必须单调递增，所以 listByHour() 取出来之后会按小时排一次序 ——
// 不能指望数据库「碰巧按插入顺序返回」，SQL 不写 ORDER BY 就是没有顺序保证。
// =============================================================================

#include <string>
#include <vector>

#include "dao/BaseDaoImpl.h"
#include "entity/HourBucket.h"

namespace neu {
namespace bank {
namespace dao {

class HourBucketDao : public BaseDaoImpl<entity::HourBucket> {
public:
    HourBucketDao() : BaseDaoImpl("hour_bucket") {}

    // 取某次仿真的全部小时桶，按小时升序
    std::vector<entity::HourBucket> listByHour(int runId) const {
        std::vector<entity::HourBucket> v = this->findByRunId(runId);

        // 插入排序（数据只有十来行）
        for (int i = 1; i < (int)v.size(); i++) {
            entity::HourBucket key = v[i];
            int j = i - 1;
            while (j >= 0 && v[j].hour > key.hour) {
                v[j + 1] = v[j];
                j = j - 1;
            }
            v[j + 1] = key;
        }
        return v;
    }

protected:
    int idOf(const entity::HourBucket& e) const { return e.id; }
    void assignId(entity::HourBucket& e, int id) const { e.id = id; }

    Columns toRow(const entity::HourBucket& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        // hour 是 MySQL 的函数名，靠 BaseDaoImpl::ident 加反引号，这里写裸名
        cols.push_back(std::make_pair(std::string("hour"), std::to_string(e.hour)));
        cols.push_back(std::make_pair(std::string("general_count"), std::to_string(e.generalCount)));
        cols.push_back(std::make_pair(std::string("special_count"), std::to_string(e.specialCount)));
        return cols;
    }

    entity::HourBucket fromRow(const Row& r) const {
        entity::HourBucket e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.hour = getI(r, "hour");
        e.generalCount = getI(r, "general_count");
        e.specialCount = getI(r, "special_count");
        return e;
    }
};

} // dao
} // bank
} // neu