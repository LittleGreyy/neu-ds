#pragma once
// 操作实体层 · 丙 · 公共基类（接口冻结）
// 每张表一个 Dao；只做 CRUD 与按条件查询，禁止跨表业务编排、禁止算统计指标。
#include <optional>
#include <vector>

namespace neu::bank::dao {

template <typename T, typename ID = int>
class BaseDao {
public:
    virtual ~BaseDao() = default;
    virtual ID insert(const T& entity) = 0;
    virtual bool update(const T& entity) = 0;
    virtual bool deleteById(ID id) = 0;
    virtual std::optional<T> findById(ID id) = 0;
    virtual std::vector<T> findAll() = 0;
};

} // namespace neu::bank::dao
