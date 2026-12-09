#pragma once
// 操作实体层 · 乙 · 对应表 `window`
// 按 runId 查窗口快照
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/Window.h"

namespace neu::bank::dao {

class WindowDao : public BaseDaoImpl<entity::Window> {
public:
    WindowDao() : BaseDaoImpl("window") {}

protected:
    int idOf(const entity::Window& e) const override { return e.id; }
};

} // namespace neu::bank::dao
