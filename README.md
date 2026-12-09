# neu-ds · 银行客户业务模拟系统（数据结构课程设计）

C++17 实现的银行排队 / 业务窗口模拟，按 **实体层 → 操作实体层(DAO) → 业务层(Service) → 前端层(View)** 四层架构组织，**每一层对应一个文件夹**；持续存储使用 **MySQL 8.0**（库 `bank_sim`，用 DataGrip 管理）。

类图、供需关系与三人分工见 [`docs/`](docs/)，本工程目录结构完全按该设计落地。

## 目录结构（层 = 文件夹）

```
neu-ds/
├── entity/     实体层   14 个实体 + 枚举，与 12 张表 1:1，只有字段与纯值计算
├── dao/        操作实体层 泛型 BaseDao/BaseDaoImpl + DBUtil(MySQL) + 12 个具体 Dao
├── service/    业务层   10 个 Service，按功能切片分给甲/乙/丙
├── view/       前端层   【冻结】本次不分工、不实现，仅保留类名清单
├── common/     横切     手写 SortedList / LinkedQueue / Random / Clock（课设核心）
├── sql/        MySQL 建库建表脚本 schema.sql
├── docs/       类图 3 张 + 分工方案 md + C++ 落地映射说明
├── tests/      分层与数据结构自检 test_layers.cpp
├── main.cpp    装配入口（非四层，仅冒烟演示）
├── CMakeLists.txt / Makefile
```

依赖方向单向、可编译性即约束：

```
view(冻结) ──▶ service ──▶ dao ──▶ entity ──▶ MySQL(bank_sim)
                  └────────┴────────┴──────▶ common（横切，可被各层使用）
```

C++ 中用命名空间固化层边界：`neu::bank::entity` / `::dao` / `::service` / `::view` / `::common`。

## 技术栈与落地方式

- **语言/标准**：C++17（CMake 3.20+），头文件名与设计类图类名一一对应。
- **数据库**：MySQL 8.0，先用 `sql/schema.sql` 在 DataGrip 里建库 `bank_sim`；`dao/DBUtil` 封装 `mysql.h` / `libmysql`。
- **双后端（重要）**：CMake 选项 `NEU_DS_USE_MYSQL` 默认 **OFF**，DAO 走内存后端，课设演示**无需启动数据库**即可编译运行；置 **ON** 时自动查找本机 `C:/Program Files/MySQL/MySQL Server 8.0` 的头与 `libmysql.lib`，走真实 SQL。两种后端接口完全一致，切换不改实体层与 Service 层。
- **数据结构（课设核心）**：`common/SortedList.h` 是手写有序链表（稳定插入，支撑事件表 / Top-N），`common/LinkedQueue.h` 是手写链式队列（叫号与派号回收），均不依赖 STL 容器，为模板类。

## 构建与运行

CLion：直接 Open 本目录，`CMakeLists.txt` 自动识别，运行目标 `neu_ds` 或 `test_layers`。

命令行：

```bash
cmake -S . -B build
cmake --build build
./build/bin/neu_ds
ctest --test-dir build --output-on-failure
```

或不用 CMake：

```bash
make run     # 编译并运行
make test    # 编译并运行自检
```

启用真实 MySQL：

```bash
cmake -S . -B build -DNEU_DS_USE_MYSQL=ON
```

## 三人分工（按功能切片，每人在三层都有自己的类）

- **甲 · S1 输入与配置域**（数据接入 / 参数管理类）：`SimulationConfig` / `ServiceLimits` / `InputRecord`、`ConfigDao` / `InputRecordDao`、`ConfigService` 与三种输入策略、`Clock` / `SortedList<T>`。
- **乙 · S2 仿真与派号域**（核心算法 / 事务处理类）：`Customer` / `Event` / `Window` / `SimulationResult` 等、5 个 Dao、`BankService` / `SimulationRunService`、`LinkedQueue<T>` / `Random`。
- **丙 · S3 统计与数据服务域**（分析查询 / 持久化服务类）：5 个报表侧实体、5 个业务侧 Dao + 公共 `BaseDao` / `BaseDaoImpl` / `DBUtil`、`StatisticsService` / `HistoryService` / `SensitivityService`。

`view/` 冻结不分工；参考项目里的 AI API 接口未纳入任何一层。

## 实现状态

| 部分 | 状态 |
|---|---|
| `common/` 两个容器 + Random + Clock | 完整实现，可直接用于课设验收 |
| `entity/` 全部实体字段与纯值方法 | 完整定义 |
| `dao/` 泛型 CRUD + DBUtil 双后端 | 完整骨架（内存后端可用，MySQL 分支接口齐备） |
| `sql/schema.sql` 12 张表 | 可直接执行 |
| `service/` 仿真主循环与统计口径 | 可运行骨架，标注 `TODO(甲/乙/丙)` 处由对应成员补全 |
| `view/` | 冻结 |

> 本工程是「按设计类图重写后的分层骨架」，用于三人按切片并行补全；原 MVC 版完整实现保留在 Git 历史（`41b95c2`）中，可随时回溯。
