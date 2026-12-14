#pragma once
// =============================================================================
// dao/BaseDao.h —— 所有 Dao 的「父接口」（纯虚类）
// -----------------------------------------------------------------------------
// 【为什么要有它】
//   业务层（service）只想「存一个客户 / 按 id 查一个客户」，
//   它不关心底下是 MySQL 还是内存、表名叫什么。
//   所以先定一个统一的接口，谁想当 Dao 就得实现这 5 个函数。
//   这就是「面向接口编程」：上层依赖接口，不依赖具体实现。
//
// 【T 和 ID 是什么】
//   这是类模板：T 是实体类型（Customer、Window…），ID 是主键类型（int）。
//   写 BaseDao<Customer> 就得到「客户 Dao 的接口」。
//
// 【std::optional<T> 是什么】
//   一个「可能装着 T、也可能空着」的盒子。
//   查 id=999 的客户，如果数据库里没有，就不能返回一个默认客户（那会骗人），
//   所以返回空盒子；调用方用 has_value() 判断有没有查到：
//
//     std::optional<Customer> r = dao.findById(1);
//     if (r.has_value()) {
//         Customer c = r.value();     // 盒子里的东西
//     }
//
// 【为什么析构函数要加 virtual】
//   如果拿父类指针指向子类对象，delete 父类指针时，
//   没有 virtual 就只调父类析构，子类里 new 出来的东西不会释放。
// =============================================================================

#include <optional>
#include <vector>

namespace neu {
namespace bank {
namespace dao {

template <typename T, typename ID = int>
class BaseDao {
public:
    virtual ~BaseDao() {}

    // 新增一条，返回主键（内存后端自己发号，MySQL 用自增 id）
    virtual ID insert(const T& entity) = 0;

    // 按主键更新，找不到返回 false
    virtual bool update(const T& entity) = 0;

    // 按主键删除
    virtual bool deleteById(ID id) = 0;

    // 按主键查一条，查不到返回空盒子
    virtual std::optional<T> findById(ID id) = 0;

    // 查全表
    virtual std::vector<T> findAll() = 0;
};

} // dao
} // bank
} // neu