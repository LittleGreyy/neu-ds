#include "dao/DBUtil.h"

namespace neu::bank::dao {

DBUtil& DBUtil::instance() {
    static DBUtil inst;
    return inst;
}

bool DBUtil::usingMysql() const {
#ifdef NEU_DS_USE_MYSQL
    return conn_ != nullptr;
#else
    return false;
#endif
}

bool DBUtil::connect(const DbConfig& cfg) {
    cfg_ = cfg;
#ifdef NEU_DS_USE_MYSQL
    conn_ = mysql_init(nullptr);
    if (!conn_) return false;
    if (!mysql_real_connect(conn_, cfg.host.c_str(), cfg.user.c_str(),
                            cfg.password.c_str(), cfg.database.c_str(),
                            cfg.port, nullptr, 0)) {
        conn_ = nullptr;
        return false;
    }
    mysql_query(conn_, "SET NAMES utf8mb4");
#endif
    connected_ = true;
    return true;
}

void DBUtil::close() {
#ifdef NEU_DS_USE_MYSQL
    if (conn_) { mysql_close(conn_); conn_ = nullptr; }
#endif
    connected_ = false;
}

bool DBUtil::execute(const std::string& sql) {
    sqlLog_.push_back(sql);
#ifdef NEU_DS_USE_MYSQL
    if (conn_) return mysql_query(conn_, sql.c_str()) == 0;
#endif
    return true;   // 内存后端：数据由 BaseDaoImpl::rows_ 持有
}

std::vector<Row> DBUtil::query(const std::string& sql) {
    sqlLog_.push_back(sql);
    std::vector<Row> rows;
#ifdef NEU_DS_USE_MYSQL
    if (conn_ && mysql_query(conn_, sql.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn_);
        if (res) {
            unsigned int n = mysql_num_fields(res);
            MYSQL_ROW r;
            while ((r = mysql_fetch_row(res)) != nullptr) {
                Row row;
                for (unsigned int i = 0; i < n; ++i) {
                    MYSQL_FIELD* f = mysql_fetch_field_direct(res, i);
                    row[f->name] = r[i] ? r[i] : "";
                }
                rows.push_back(row);
            }
            mysql_free_result(res);
        }
    }
#endif
    return rows;   // 内存后端由 BaseDaoImpl 提供数据
}

std::string DBUtil::escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (char c : s) {
        switch (c) {
            case '\'': out += "\\'"; break;
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default:   out += c;
        }
    }
    return out;
}

} // namespace neu::bank::dao
