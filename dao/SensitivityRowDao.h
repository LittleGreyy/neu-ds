#pragma once
// 操作实体层 · 丙 · 对应表 `sensitivity_row`
// 敏感性对比结果落库
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/SensitivityRow.h"

namespace neu::bank::dao {

class SensitivityRowDao : public BaseDaoImpl<entity::SensitivityRow> {
public:
    SensitivityRowDao() : BaseDaoImpl("sensitivity_row") {}

protected:
    int idOf(const entity::SensitivityRow& e) const override { return e.id; }
};

} // namespace neu::bank::dao
