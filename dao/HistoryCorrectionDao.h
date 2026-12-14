#pragma once
// =============================================================================
// dao/HistoryCorrectionDao.h —— 操作 history_correction 表（人工修改流水）
// -----------------------------------------------------------------------------
// 只追加，不改不删：审计日志的规矩。
// 基类虽然提供了 update / deleteById，但业务代码里一次都不该调。
// 真的写错了，正确做法是再追加一条反向记录说明情况。
//
// 四个字符串列（field / old_value / new_value / reason）和 op_time
// 都必须走 quote()：理由里出现单引号（"客户说'不想等'"）是常态。
// =============================================================================

#include <string>
#include <vector>

#include "dao/BaseDaoImpl.h"
#include "entity/HistoryCorrection.h"

namespace neu {
namespace bank {
namespace dao {

class HistoryCorrectionDao : public BaseDaoImpl<entity::HistoryCorrection> {
public:
    HistoryCorrectionDao() : BaseDaoImpl("history_correction") {}

    // 某次仿真的全部修改流水，按操作时间升序；同一秒内按 id 升序
    std::vector<entity::HistoryCorrection> listCorrections(int runId) const {
        std::vector<entity::HistoryCorrection> v = this->findByRunId(runId);

        for (int i = 1; i < (int)v.size(); i++) {
            entity::HistoryCorrection key = v[i];
            int j = i - 1;
            while (j >= 0 && v[j].opTime > key.opTime) {
                v[j + 1] = v[j];
                j = j - 1;
            }
            v[j + 1] = key;
        }
        return v;
    }

    // 按票号查这个客户的全部修改历史
    // 注意：票号只在一次 run 内唯一，跨 run 会重复，严格用法应再加 runId 条件
    std::vector<entity::HistoryCorrection> findByTicket(int ticket) {
        std::vector<entity::HistoryCorrection> all = this->findAll();
        std::vector<entity::HistoryCorrection> out;

        for (int i = 0; i < (int)all.size(); i++) {
            if (all[i].ticket == ticket) {
                out.push_back(all[i]);
            }
        }
        return out;
    }

protected:
    int idOf(const entity::HistoryCorrection& e) const { return e.id; }
    void assignId(entity::HistoryCorrection& e, int id) const { e.id = id; }

    Columns toRow(const entity::HistoryCorrection& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("ticket"), std::to_string(e.ticket)));
        cols.push_back(std::make_pair(std::string("field"), quote(e.field)));
        cols.push_back(std::make_pair(std::string("old_value"), quote(e.oldValue)));
        cols.push_back(std::make_pair(std::string("new_value"), quote(e.newValue)));
        cols.push_back(std::make_pair(std::string("reason"), quote(e.reason)));
        cols.push_back(std::make_pair(std::string("op_time"), quote(e.opTime)));
        return cols;
    }

    entity::HistoryCorrection fromRow(const Row& r) const {
        entity::HistoryCorrection e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.ticket = getI(r, "ticket");
        e.field = getS(r, "field");
        e.oldValue = getS(r, "old_value");
        e.newValue = getS(r, "new_value");
        e.reason = getS(r, "reason");
        e.opTime = getS(r, "op_time");
        return e;
    }
};

} // dao
} // bank
} // neu