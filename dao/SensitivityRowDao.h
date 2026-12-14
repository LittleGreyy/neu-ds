#pragma once
// =============================================================================
// dao/SensitivityRowDao.h —— 操作 sensitivity_row 表（敏感性对比的一行）
// -----------------------------------------------------------------------------
// 一行 = 一种窗口方案的结果：开几个窗口、几个特殊窗口、对应哪份报表。
// 报表本体在 simulation_report 表里，这里只存一个 report_id 指过去。
//
// 顺序很重要：必须先 saveReport() 拿到 id，再填 row.reportId，最后 insert 本行。
// 顺序反了就会存下一堆 report_id = 0 的孤儿行 —— 列表能看到「窗口 3 个」，
// 点进去查详情却什么都没有，而且不报任何错。
// =============================================================================

#include <string>
#include <vector>

#include "dao/BaseDaoImpl.h"
#include "entity/SensitivityRow.h"

namespace neu {
namespace bank {
namespace dao {

class SensitivityRowDao : public BaseDaoImpl<entity::SensitivityRow> {
public:
    SensitivityRowDao() : BaseDaoImpl("sensitivity_row") {}

    // 取某次分析的全部行，按窗口数升序（画折线图要横轴单调）
    std::vector<entity::SensitivityRow> listByWindows(int runId) const {
        std::vector<entity::SensitivityRow> v = this->findByRunId(runId);

        for (int i = 1; i < (int)v.size(); i++) {
            entity::SensitivityRow key = v[i];
            int j = i - 1;
            while (j >= 0 && v[j].windows > key.windows) {
                v[j + 1] = v[j];
                j = j - 1;
            }
            v[j + 1] = key;
        }
        return v;
    }

protected:
    int idOf(const entity::SensitivityRow& e) const { return e.id; }
    void assignId(entity::SensitivityRow& e, int id) const { e.id = id; }

    // report 成员故意不落库：它归 simulation_report 表管
    Columns toRow(const entity::SensitivityRow& e) const {
        Columns cols;
        cols.push_back(std::make_pair(std::string("run_id"), std::to_string(e.runId)));
        cols.push_back(std::make_pair(std::string("windows"), std::to_string(e.windows)));
        cols.push_back(std::make_pair(std::string("special_windows"), std::to_string(e.specialWindows)));
        cols.push_back(std::make_pair(std::string("report_id"), std::to_string(e.reportId)));
        return cols;
    }

    // 读回来的 report 是空报表，需要调用方拿 reportId 再查一次
    entity::SensitivityRow fromRow(const Row& r) const {
        entity::SensitivityRow e;
        e.id = getI(r, "id");
        e.runId = getI(r, "run_id");
        e.windows = getI(r, "windows");
        e.specialWindows = getI(r, "special_windows");
        e.reportId = getI(r, "report_id");
        return e;
    }
};

} // dao
} // bank
} // neu