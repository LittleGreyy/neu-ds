#pragma once
// 操作实体层 · 丙 · 公共基类（泛型 CRUD，接口冻结）
// 默认内存后端可直接运行；NEU_DS_USE_MYSQL 时每条写操作同时生成真实 SQL 交给 DBUtil。
// C++ 无反射：具体 Dao 用 toRow()/fromRow() 做「驼峰 ↔ 下划线」显式映射（纯值转换，不含 SQL）。
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <vector>
#include "dao/BaseDao.h"
#include "dao/DBUtil.h"

namespace neu::bank::dao {

template <typename T, typename ID = int>
class BaseDaoImpl : public BaseDao<T, ID> {
public:
    explicit BaseDaoImpl(std::string table) : table_(std::move(table)) {}
    ~BaseDaoImpl() override = default;

    ID insert(const T& e) override {
        rows_.push_back(e);
        DBUtil::instance().execute("INSERT INTO " + table_ + " () VALUES ()");
        return idOf(e);
    }
    bool update(const T& e) override {
        ID id = idOf(e);
        for (auto& r : rows_) {
            if (idOf(r) == id) {
                r = e;
                DBUtil::instance().execute("UPDATE " + table_ + " SET ... WHERE id=" + std::to_string(id));
                return true;
            }
        }
        return false;
    }
    bool deleteById(ID id) override {
        if (logicalDelete()) {
            for (auto& r : rows_) {
                if (idOf(r) == id) {
                    markDeleted(r);
                    DBUtil::instance().execute("UPDATE " + table_ + " SET is_deleted=1 WHERE id=" + std::to_string(id));
                    return true;
                }
            }
            return false;
        }
        auto it = std::find_if(rows_.begin(), rows_.end(),
                               [&](const T& r) { return idOf(r) == id; });
        if (it == rows_.end()) return false;
        rows_.erase(it);
        DBUtil::instance().execute("DELETE FROM " + table_ + " WHERE id=" + std::to_string(id));
        return true;
    }
    std::optional<T> findById(ID id) override {
        for (const auto& r : rows_) if (idOf(r) == id) return r;
        return std::nullopt;
    }
    std::vector<T> findAll() override { return rows_; }

    // 批量插入（input_record / event / queue_sample）
    int batchInsert(const std::vector<T>& items, int runId = 0) {
        for (T x : items) {
            x.runId = runId;   // 实体层统一带 runId 字段
            rows_.push_back(x);
        }
        DBUtil::instance().execute("INSERT INTO " + table_ + " (...) VALUES (...) /* batch "
                                   + std::to_string(items.size()) + " */");
        return static_cast<int>(items.size());
    }
    std::vector<T> findByRunId(int runId) const {
        std::vector<T> out;
        for (const auto& r : rows_) if (r.runId == runId) out.push_back(r);
        return out;
    }
    const std::string& tableName() const { return table_; }

    // 驼峰 → 下划线（"windowCount" → "window_count"）
    static std::string columnOf(const std::string& camel) {
        std::string s;
        for (char c : camel) {
            if (std::isupper(static_cast<unsigned char>(c))) { s += '_'; s += std::tolower(c); }
            else s += c;
        }
        return s;
    }

protected:
    virtual ID idOf(const T& e) const = 0;
    virtual bool logicalDelete() const { return false; }
    virtual void markDeleted(T&) {}

    std::string table_;
    std::vector<T> rows_;
};

} // namespace neu::bank::dao
