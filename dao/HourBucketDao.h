#pragma once
// 操作实体层 · 丙 · 对应表 `hour_bucket`
// 分时聚合落库
#include <optional>
#include <vector>
#include "dao/BaseDaoImpl.h"
#include "entity/HourBucket.h"

namespace neu::bank::dao {

class HourBucketDao : public BaseDaoImpl<entity::HourBucket> {
public:
    HourBucketDao() : BaseDaoImpl("hour_bucket") {}

protected:
    int idOf(const entity::HourBucket& e) const override { return e.id; }
};

} // namespace neu::bank::dao
