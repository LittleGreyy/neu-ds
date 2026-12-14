#pragma once
// =============================================================================
// dao/BaseDaoImpl.h —— BaseDao 的通用实现（模板类，头文件里写全）
// -----------------------------------------------------------------------------
// 【它负责什么】
//   五个 CRUD 已经在这里写好了，具体 Dao 只要告诉它三件事：
//     1) 表名（构造时传字符串）
//     2) 实体的主键怎么读（idOf）
//     3) 实体和「一行数据」怎么互相转换（toRow / fromRow）
//   剩下的拼 SQL、发号、维护内存副本，全部在基类里做一次。
//
// 【两种后端怎么共存】
//   每个 Dao 内部都有一个 rows_ 向量，它既是内存后端的数据本体，
//   也是 MySQL 后端的一份内存副本。
//     · 内存后端：CRUD 全在 rows_ 上做，SQL 只写进日志不执行；
//     · MySQL 后端：先拼 SQL 执行，成功后再同步 rows_。
//   这样上层代码不用写 if，切换后端只需要编译时开关。
//
// 【toRow 返回空的含义】
//   返回空表示「这张表还没写列映射」，此时不能拼 SQL（拼出来是语法错），
//   于是退化成「只写内存 + 日志里留一条 note」。
//   这样甲乙还没写完的 Dao 也能编过、也能演示，不会因为一张表没映射就全崩。
// =============================================================================

#include <cstdlib>   // atoi, atoll, atof
#include <string>
#include <utility>   // pair
#include <vector>

#include "dao/BaseDao.h"
#include "dao/DBUtil.h"

namespace neu {
namespace bank {
namespace dao {

// 一对「列名, 值」。值已经转义好，可以直接拼进 SQL。
typedef std::vector<std::pair<std::string, std::string> > Columns;

template <typename T, typename ID = int>
class BaseDaoImpl : public BaseDao<T, ID> {
public:
    explicit BaseDaoImpl(const std::string& table) {
        table_ = table;
        nextId_ = (ID)1;
    }

    // -------------------------------------------------------------------------
    // 新增
    //   步骤：① 处理主键（没给就发一个号）
    //         ② 实体转成列
    //         ③ 拼 INSERT 并执行
    //         ④ 在内存副本里也存一份
    // -------------------------------------------------------------------------
    ID insert(const T& entity) {
        T row = entity;

        // ① 主键
        if (idOf(row) == 0) {
            // 内存后端没人替我们自增，只能自己发号
            if (DBUtil::instance().usingMysql() == false) {
                assignId(row, nextId_);
                nextId_ = nextId_ + 1;
            }
        } else {
            // 外部已经指定了更大的 id，发号器要跳到它后面，避免以后撞号
            if (idOf(row) >= nextId_) {
                nextId_ = idOf(row) + 1;
            }
        }

        // ② 实体 → 列
        Columns cols = toRow(row);
        if (cols.size() == 0) {
            // 这张表没写映射，只能存内存
            DBUtil::instance().note("[skip] 表 " + table_ + " 没有 toRow()，本条未生成 SQL");
            rows_.push_back(row);
            return idOf(row);
        }

        // ③ 拼 SQL：INSERT INTO `表` (`列1`, `列2`) VALUES (值1, 值2)
        std::string sql = "INSERT INTO " + ident(table_) + " ("
                        + columnNames(cols) + ") VALUES ("
                        + columnValues(cols) + ")";

        if (DBUtil::instance().execute(sql) == false) {
            return (ID)0;      // 写库失败，返回 0 表示没插进去
        }

        // MySQL 的自增 id 要读回来填进实体，否则调用方拿不到主键
        if (DBUtil::instance().usingMysql()) {
            assignId(row, (ID)DBUtil::instance().lastInsertId());
        }

        // ④ 内存副本
        rows_.push_back(row);
        return idOf(row);
    }

    // -------------------------------------------------------------------------
    // 更新：先确认这条存在，再拼 UPDATE ... WHERE id=...
    // -------------------------------------------------------------------------
    bool update(const T& entity) {
        int pos = indexOf(idOf(entity));

        // 内存后端：找不到就是没这条，直接失败
        // MySQL 后端：内存副本可能是空的（数据是别处写进去的），不能因此拒绝
        if (DBUtil::instance().usingMysql() == false && pos < 0) {
            return false;
        }

        Columns cols = toRow(entity);
        if (cols.size() == 0) {
            DBUtil::instance().note("[skip] 表 " + table_ + " 没有 toRow()，本条未生成 SQL");
            if (pos >= 0) rows_[pos] = entity;
            return true;
        }

        std::string sql = "UPDATE " + ident(table_) + " SET "
                        + assignments(cols)
                        + " WHERE id=" + std::to_string(idOf(entity));

        if (DBUtil::instance().execute(sql) == false) {
            return false;
        }

        if (pos >= 0) rows_[pos] = entity;
        return true;
    }

    // -------------------------------------------------------------------------
    // 删除
    //   默认是物理删除（DELETE）。
    //   如果子类把 logicalDelete() 覆盖成 true，就改成 UPDATE is_deleted=1，
    //   行还留在表里，只是查询时过滤掉 —— 客户表就是这么做的。
    // -------------------------------------------------------------------------
    bool deleteById(ID id) {
        std::string sql;
        if (logicalDelete()) {
            sql = "UPDATE " + ident(table_) + " SET is_deleted=1 WHERE id="
                + std::to_string(id);
        } else {
            sql = "DELETE FROM " + ident(table_) + " WHERE id=" + std::to_string(id);
        }

        if (DBUtil::instance().execute(sql) == false) {
            return false;
        }

        // 同步内存副本
        int pos = indexOf(id);
        if (pos >= 0) {
            if (logicalDelete()) {
                markDeleted(rows_[pos]);       // 只置标记位
            } else {
                rows_.erase(rows_.begin() + pos);   // 真的从 vector 里删掉
            }
        }
        return true;
    }

    // -------------------------------------------------------------------------
    // 按主键查一条
    // -------------------------------------------------------------------------
    std::optional<T> findById(ID id) {
        if (DBUtil::instance().usingMysql()) {
            std::string sql = "SELECT * FROM " + ident(table_)
                            + " WHERE id=" + std::to_string(id);
            std::vector<Row> rs = DBUtil::instance().query(sql);
            if (rs.size() == 0) {
                return std::nullopt;           // 空盒子 = 没查到
            }
            return fromRow(rs[0]);
        }

        int pos = indexOf(id);
        if (pos < 0) {
            return std::nullopt;
        }
        return rows_[pos];
    }

    // 查全表
    std::vector<T> findAll() {
        if (DBUtil::instance().usingMysql()) {
            std::vector<T> out;
            std::vector<Row> rs = DBUtil::instance().query("SELECT * FROM " + ident(table_));
            for (int i = 0; i < (int)rs.size(); i++) {
                out.push_back(fromRow(rs[i]));
            }
            return out;
        }
        return rows_;
    }

    // -------------------------------------------------------------------------
    // 批量插入：一次仿真几百上千行明细，逐条 INSERT 太慢，
    // 拼成一条 INSERT ... VALUES (...), (...), (...) 一次写完。
    // runId 参数会强制盖到每一行上，避免调用方忘了赋值。
    // -------------------------------------------------------------------------
    int batchInsert(const std::vector<T>& items, int runId = 0) {
        if (items.size() == 0) return 0;

        // 用第一条试一下这张表有没有映射
        T probe = items[0];
        probe.runId = runId;
        Columns cols = toRow(probe);

        if (cols.size() == 0) {
            DBUtil::instance().note("[skip] 表 " + table_ + " 没有 toRow()，批量插入未生成 SQL");
            for (int i = 0; i < (int)items.size(); i++) {
                T x = items[i];
                x.runId = runId;
                rows_.push_back(x);
            }
            return (int)items.size();
        }

        std::string allValues;
        for (int i = 0; i < (int)items.size(); i++) {
            T x = items[i];
            x.runId = runId;

            // 内存后端逐行发号
            if (idOf(x) == 0 && DBUtil::instance().usingMysql() == false) {
                assignId(x, nextId_);
                nextId_ = nextId_ + 1;
            }

            if (i > 0) allValues += ", ";
            allValues += "(" + columnValues(toRow(x)) + ")";

            rows_.push_back(x);
        }

        std::string sql = "INSERT INTO " + ident(table_) + " ("
                        + columnNames(cols) + ") VALUES " + allValues;

        if (DBUtil::instance().execute(sql) == false) {
            return 0;
        }
        return (int)items.size();
    }

    // 按批次号查（所有业务表都带 run_id）
    std::vector<T> findByRunId(int runId) const {
        std::vector<T> out;

        if (DBUtil::instance().usingMysql()) {
            std::string sql = "SELECT * FROM " + ident(table_)
                            + " WHERE run_id=" + std::to_string(runId);
            std::vector<Row> rs = DBUtil::instance().query(sql);
            for (int i = 0; i < (int)rs.size(); i++) {
                out.push_back(fromRow(rs[i]));
            }
            return out;
        }

        for (int i = 0; i < (int)rows_.size(); i++) {
            if (rows_[i].runId == runId) {
                out.push_back(rows_[i]);
            }
        }
        return out;
    }

    const std::string& tableName() const { return table_; }

    // 给自检用的两个包装：toRow / fromRow 在 protected 里，外面调不到
    Columns rowOf(const T& e) const { return toRow(e); }
    T entityOf(const Row& r) const { return fromRow(r); }

    // =======================================================================
    // 下面这几个 static 小工具，子类的 toRow / fromRow 里直接用
    // =======================================================================

    // 给表名、列名加反引号。
    // 因为 count、hour、type、field 这些都是 MySQL 的关键字/函数名，
    // 不加反引号会报语法错。统一过这一层就不用记哪个是关键字。
    static std::string ident(const std::string& name) {
        return "`" + name + "`";
    }

    // 字符串值加单引号并转义。数字不用，因为 std::to_string 出来只有数字和负号。
    static std::string quote(const std::string& raw) {
        return "'" + DBUtil::escape(raw) + "'";
    }

    // 从一行里取字符串。列不存在就返回默认值，不抛异常。
    static std::string getS(const Row& row, const std::string& key,
                            const std::string& def = "") {
        std::map<std::string, std::string>::const_iterator it = row.find(key);
        if (it == row.end()) return def;
        return it->second;
    }

    static int getI(const Row& row, const std::string& key, int def = 0) {
        std::map<std::string, std::string>::const_iterator it = row.find(key);
        if (it == row.end()) return def;
        if (it->second.empty()) return def;
        return atoi(it->second.c_str());
    }

    static long long getL(const Row& row, const std::string& key, long long def = 0) {
        std::map<std::string, std::string>::const_iterator it = row.find(key);
        if (it == row.end()) return def;
        if (it->second.empty()) return def;
        return atoll(it->second.c_str());
    }

    static double getD(const Row& row, const std::string& key, double def = 0.0) {
        std::map<std::string, std::string>::const_iterator it = row.find(key);
        if (it == row.end()) return def;
        if (it->second.empty()) return def;
        return atof(it->second.c_str());
    }

    // 布尔：数据库里用 "0"/"1" 存，除了 "0" 都算 true
    static bool getB(const Row& row, const std::string& key, bool def = false) {
        std::map<std::string, std::string>::const_iterator it = row.find(key);
        if (it == row.end()) return def;
        if (it->second.empty()) return def;
        return it->second != "0";
    }

protected:
    // -----------------------------------------------------------------------
    // 子类必须实现的：从实体里读出主键。
    // C++ 没有反射，基类没办法知道「哪个字段是 id」，只能让子类说一声。
    // -----------------------------------------------------------------------
    virtual ID idOf(const T& e) const = 0;

    // -----------------------------------------------------------------------
    // 子类可以覆盖的三个钩子（都有默认空实现，不覆盖也能编过）
    // -----------------------------------------------------------------------

    // 把主键写回实体（MySQL 自增 id 要用）
    virtual void assignId(T&, ID) const {}

    // 实体 → 列。返回空 = 这张表还没写映射
    virtual Columns toRow(const T&) const { return Columns(); }

    // 一行 → 实体
    virtual T fromRow(const Row&) const { return T(); }

    // 删除语义：true 用逻辑删除（UPDATE is_deleted=1），false 用物理删除
    virtual bool logicalDelete() const { return false; }

    // 逻辑删除时同步内存副本
    virtual void markDeleted(T&) {}

    std::string table_;      // 表名
    std::vector<T> rows_;    // 内存数据（也是 MySQL 的本地副本）
    ID nextId_;              // 内存后端的发号器

private:
    // 在内存副本里找主键对应的下标，找不到返回 -1
    int indexOf(ID id) const {
        for (int i = 0; i < (int)rows_.size(); i++) {
            if (idOf(rows_[i]) == id) return i;
        }
        return -1;
    }

    // 拼 "`a`, `b`, `c`"
    static std::string columnNames(const Columns& cols) {
        std::string s;
        for (int i = 0; i < (int)cols.size(); i++) {
            if (i > 0) s += ", ";
            s += ident(cols[i].first);
        }
        return s;
    }

    // 拼 "值1, 值2, 值3"
    static std::string columnValues(const Columns& cols) {
        std::string s;
        for (int i = 0; i < (int)cols.size(); i++) {
            if (i > 0) s += ", ";
            s += cols[i].second;
        }
        return s;
    }

    // 拼 "`a`=值1, `b`=值2"（UPDATE 用）
    static std::string assignments(const Columns& cols) {
        std::string s;
        for (int i = 0; i < (int)cols.size(); i++) {
            if (i > 0) s += ", ";
            s += ident(cols[i].first) + "=" + cols[i].second;
        }
        return s;
    }
};

} // dao
} // bank
} // neu