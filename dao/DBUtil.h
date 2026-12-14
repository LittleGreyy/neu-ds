#pragma once
// =============================================================================
// dao/DBUtil.h —— 数据库工具（整个项目只有一个实例）
// -----------------------------------------------------------------------------
// 【它负责什么】
//   1) 保存数据库连接配置（DbConfig：主机、端口、用户名、密码、库名）
//   2) 真正去连 MySQL（只有编译时打开 NEU_DS_USE_MYSQL 才编进去）
//   3) 执行 SQL：写用 execute()，读取用 query()
//   4) 把每一步 SQL 记进 sqlLog()，方便答辩时证明「真的生成了 SQL」
//
// 【两种后端，一套接口】
//   本项目可以编出两种版本：
//     · 内存后端（默认）：不连数据库，数据放在各个 Dao 自己的 rows_ 里。
//       适合没装 MySQL 的电脑，演示照样能跑。
//     · MySQL 后端：编译时加 -DNEU_DS_USE_MYSQL 并链接 libmysql，
//       数据真的写进 bank_sim 库的 12 张表。
//   上层的 Dao 代码完全一样，区别只在 DBUtil 内部用 #ifdef 分流。
//
// 【为什么用 Row = map<string,string>】
//   SELECT 的结果是「一行一行的，每行有列名和值」。
//   用 map 存「列名 → 值」，取值时写 row["run_id"] 就行，
//   不用记住第几列是什么（换数据库、加列都不会错位）。
//   所有值都先当字符串，Dao 里再用 getI/getD 转成 int/double。
// =============================================================================

#include <map>
#include <string>
#include <vector>

#ifdef NEU_DS_USE_MYSQL
#include <mysql.h>
#endif

namespace neu {
namespace bank {
namespace dao {

// 一行查询结果：列名 → 值（都是字符串）
typedef std::map<std::string, std::string> Row;

// 连接配置
struct DbConfig {
    std::string host = "127.0.0.1";
    int port = 3306;
    std::string user = "root";
    std::string password = "";          // 本机 MySQL 一般没设密码
    std::string database = "bank_sim";  // 和 sql/schema.sql 里的库名一致
};

class DBUtil {
public:
    // 取全局唯一实例。
    // 写法：函数里的 static 变量，第一次调用时创建，之后一直用同一个，
    // 程序结束时自动销毁。比写全局变量安全（不会出现初始化顺序问题）。
    static DBUtil& instance();

    // 建连接。内存后端也会返回 true（表示「可以开始干活」）。
    bool connect(const DbConfig& cfg);

    // 关连接，可以重复调用
    void close();

    bool connected() const { return connected_; }

    // 当前是不是真的连着 MySQL
    bool usingMysql() const;

    // 执行 INSERT / UPDATE / DELETE。成功 true，失败 false（原因看 lastError）
    bool execute(const std::string& sql);

    // 执行 SELECT，把结果一行一行装进 vector 返回
    std::vector<Row> query(const std::string& sql);

    // 把字符串里的单引号、反斜杠转义，防止拼 SQL 时被截断或注入
    static std::string escape(const std::string& s);

    // 所有执行过的 SQL（含 note 写的说明行）
    const std::vector<std::string>& sqlLog() const { return sqlLog_; }

    // 记一条「没有生成 SQL」的说明，比如「本表没写映射，跳过」
    void note(const std::string& message);

    // 上一条 INSERT 的自增主键（MySQL 后端才有意义，内存后端返回 0）
    unsigned long long lastInsertId() const;

    // 最近一次失败的原因
    const std::string& lastError() const { return lastError_; }

private:
    // 构造函数私有：外面只能通过 instance() 拿对象，保证只有一个
    DBUtil() {}
    DBUtil(const DBUtil&) = delete;
    DBUtil& operator=(const DBUtil&) = delete;

    bool connected_;                  // 是否已连接（内存后端也算「可用」）
    std::vector<std::string> sqlLog_; // SQL 流水
    std::string lastError_;           // 最近一次错误

#ifdef NEU_DS_USE_MYSQL
    MYSQL* conn_;                     // 真正的 MySQL 连接句柄
    unsigned long long lastInsertId_; // mysql_insert_id 的结果
#endif
};

} // dao
} // bank
} // neu