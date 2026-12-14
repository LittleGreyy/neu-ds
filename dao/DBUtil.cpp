#include "dao/DBUtil.h"

namespace neu {
namespace bank {
namespace dao {

// -----------------------------------------------------------------------------
// 全局唯一实例
// -----------------------------------------------------------------------------
DBUtil& DBUtil::instance() {
    static DBUtil onlyOne;   // 第一次调用时构造，之后都返回它
    return onlyOne;
}

// -----------------------------------------------------------------------------
// 构造函数是私有的，这里没法写；成员在类里给默认值，
// 但 conn_ 这种指针必须在第一次使用前置空，所以放到 connect() 里判断。
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// 连接
//   内存后端：只把 connected_ 置 true，表示「可以开始干活」。
//   MySQL 后端：mysql_init → mysql_real_connect → SET NAMES utf8mb4。
// -----------------------------------------------------------------------------
bool DBUtil::connect(const DbConfig& cfg) {
    connected_ = false;
    lastError_ = "";

#ifdef NEU_DS_USE_MYSQL
    conn_ = mysql_init(NULL);
    if (conn_ == NULL) {
        lastError_ = "mysql_init 失败（内存不够？）";
        return false;
    }

    if (mysql_real_connect(conn_, cfg.host.c_str(), cfg.user.c_str(),
                           cfg.password.c_str(), cfg.database.c_str(),
                           cfg.port, NULL, 0) == NULL) {
        // 先取错误文本，再清句柄：句柄一清就拿不到错误信息了
        lastError_ = mysql_error(conn_);
        mysql_close(conn_);
        conn_ = NULL;
        return false;
    }

    // 库和表都是 utf8mb4，连接不设的话中文会变乱码。
    // 这一步失败不影响连接本身，所以不返回 false。
    mysql_query(conn_, "SET NAMES utf8mb4");
#else
    // 内存后端用不到这些参数，加一句「我知道它没用」消掉编译警告
    (void)cfg;
#endif

    connected_ = true;
    return true;
}

void DBUtil::close() {
#ifdef NEU_DS_USE_MYSQL
    if (conn_ != NULL) {
        mysql_close(conn_);
        conn_ = NULL;
    }
#endif
    connected_ = false;
}

bool DBUtil::usingMysql() const {
#ifdef NEU_DS_USE_MYSQL
    return conn_ != NULL;
#else
    return false;
#endif
}

// -----------------------------------------------------------------------------
// 执行写语句（INSERT / UPDATE / DELETE）
// 不管成功失败，SQL 都先记进日志 —— 失败的那条恰恰最需要回看。
// -----------------------------------------------------------------------------
bool DBUtil::execute(const std::string& sql) {
    sqlLog_.push_back(sql);

#ifdef NEU_DS_USE_MYSQL
    if (conn_ == NULL) {
        lastError_ = "还没有连接数据库";
        return false;
    }
    if (mysql_query(conn_, sql.c_str()) != 0) {
        lastError_ = mysql_error(conn_);
        return false;
    }
    lastInsertId_ = mysql_insert_id(conn_);
    return true;
#else
    // 内存后端：数据在 Dao 的 rows_ 里，这里只留一条日志
    return true;
#endif
}

// -----------------------------------------------------------------------------
// 执行查询（SELECT）
//   mysql_store_result 把整个结果集先搬到本地内存，再一行行取。
//   mysql_fetch_fields 拿到列名，mysql_fetch_row 拿到一行值（都是字符串），
//   拼成 Row 放进 vector。
// -----------------------------------------------------------------------------
std::vector<Row> DBUtil::query(const std::string& sql) {
    sqlLog_.push_back(sql);
    std::vector<Row> rows;

#ifdef NEU_DS_USE_MYSQL
    if (conn_ == NULL) return rows;

    if (mysql_query(conn_, sql.c_str()) != 0) {
        lastError_ = mysql_error(conn_);
        return rows;
    }

    MYSQL_RES* res = mysql_store_result(conn_);
    if (res == NULL) {
        lastError_ = mysql_error(conn_);
        return rows;
    }

    unsigned int fieldCount = mysql_num_fields(res);
    MYSQL_FIELD* fields = mysql_fetch_fields(res);

    MYSQL_ROW line;
    while ((line = mysql_fetch_row(res)) != NULL) {
        // 每列的真实长度：字符串里可能有 '\0'，不能只用 c_str()
        unsigned long* lengths = mysql_fetch_lengths(res);
        Row row;
        for (unsigned int i = 0; i < fieldCount; i++) {
            std::string value;
            if (line[i] != NULL) {
                value.assign(line[i], lengths[i]);
            }
            row[fields[i].name] = value;
        }
        rows.push_back(row);
    }

    mysql_free_result(res);
#endif

    return rows;
}

// -----------------------------------------------------------------------------
// SQL 字符串转义：手工拼 SQL 时的唯一防线。
// 单引号不转义，就会把 '客户说'不想等'' 这样的内容截断，后半句会被当 SQL 执行。
// -----------------------------------------------------------------------------
std::string DBUtil::escape(const std::string& s) {
    std::string out;
    for (int i = 0; i < (int)s.size(); i++) {
        char c = s[i];
        if (c == '\'') {
            out += "\\'";
        } else if (c == '\\') {
            out += "\\\\";
        } else if (c == '"') {
            out += "\\\"";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\0') {
            out += "\\0";
        } else {
            out += c;
        }
    }
    return out;
}

void DBUtil::note(const std::string& message) {
    sqlLog_.push_back("[note] " + message);
}

unsigned long long DBUtil::lastInsertId() const {
#ifdef NEU_DS_USE_MYSQL
    return lastInsertId_;
#else
    return 0ULL;
#endif
}

} // dao
} // bank
} // neu