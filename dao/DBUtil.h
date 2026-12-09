#pragma once
// 操作实体层 · 丙（公共基类，唯一维护人；接口冻结后三人只调用不改）
// 默认内存后端；定义 NEU_DS_USE_MYSQL 后经 MySQL C API 走真实 SQL。
#include <map>
#include <string>
#include <vector>

#ifdef NEU_DS_USE_MYSQL
#include <mysql.h>
#endif

namespace neu::bank::dao {

using Row = std::map<std::string, std::string>;

struct DbConfig {
    std::string host = "127.0.0.1";
    unsigned int port = 3306;
    std::string user = "root";
    std::string password;
    std::string database = "bank_sim";
};

class DBUtil {
public:
    static DBUtil& instance();

    bool connect(const DbConfig& cfg);
    void close();
    bool connected() const { return connected_; }
    bool usingMysql() const;

    // 写操作：MySQL 后端真实执行；内存后端记录 SQL 供审计
    bool execute(const std::string& sql);
    // 读操作：MySQL 后端返回行集；内存后端的数据由 BaseDaoImpl::rows_ 持有
    std::vector<Row> query(const std::string& sql);

    static std::string escape(const std::string& s);
    const std::vector<std::string>& sqlLog() const { return sqlLog_; }

private:
    DBUtil() = default;
    DBUtil(const DBUtil&) = delete;
    DBUtil& operator=(const DBUtil&) = delete;

    DbConfig cfg_;
    bool connected_ = false;
    std::vector<std::string> sqlLog_;
#ifdef NEU_DS_USE_MYSQL
    MYSQL* conn_ = nullptr;
#endif
};

} // namespace neu::bank::dao
