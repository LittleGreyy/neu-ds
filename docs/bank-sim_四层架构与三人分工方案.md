# bank-sim 四层架构重构与三人分工方案

> **目标项目**：银行客户业务模拟系统 `bank-sim`（分享对话记录中的项目，原 C++ / MVC，实测 3519 行、30 个类型）
> **架构参考**：`neusoft-double_UI`（东软颐养中心，Java 四层：`pojo` / `dao` / `service` / `view` + MySQL 8.x，DataGrip 管理）
> **本次范围**：只划分 **实体层、DAO 层、Service 层**；**view 层冻结不分工**；参考项目里的 AI API 接口（`YuanQiClient`、`AiAssistantPanel`）一律不纳入
> **小组**：3 人（甲 / 乙 / 丙）
> **版本**：v3.0 —— 用四层架构 + 按功能切片分工，替代对话记录中 MVC 版的 v2.0 结论

---

## 0. 结论摘要

- **分层**：实体层（entity/pojo）→ 操作实体层（dao）→ 业务层（service）→ 前端层（view，冻结），单向依赖；另有横切的 `common` 工具包与 MySQL 存储。
- **存储**：MySQL 8.x，库名 `bank_sim`，用 DataGrip 建库建表；每个实体类对应一张表，DAO 层用 `BaseDaoImpl<T, ID>` 泛型 CRUD（照搬参考项目的做法）。
- **分工方式**：**按功能切片，不按层**。切成 3 个端到端功能域，**每人在实体层、DAO 层、Service 层都有自己的类**，重心放在实体层与 DAO 层（对应建表与 SQL）。
- **三个人的类别**：
  - **甲 = S1 输入与配置域**（数据接入 / 参数管理类），标志类 `SortedList<T>`、`SimulationConfig`
  - **乙 = S2 仿真与派号域**（核心算法 / 事务处理类），标志类 `LinkedQueue<T>`、`BankService`
  - **丙 = S3 统计与数据服务域**（分析查询 / 持久化服务类），标志类 `SimulationReport`、`HistoryService`
- **呼应对话中的要求**：甲拿 `SortedList<T>`（题面里的 OrderedList），乙拿 `LinkedQueue<T>`，两人各自还要写自己的实体、Dao 和 Service，不是"一人一层"。
- **冲突防线**：共享的 `BaseDao` / `BaseDaoImpl` / `DBUtil` 与实体类字段**先冻结**，跨切片调用只允许走冻结接口。

---

## 1. 架构迁移：从 MVC 到四层

### 1.1 参考项目提供了什么

`neusoft-double_UI` 的划分方式被直接借用：

| 参考项目 | 本方案 |
|---|---|
| `src/pojo/`（与数据库表一一对应的实体） | `entity/` 实体层 |
| `src/dao/BaseDao.java` + `BaseDaoImpl.java`（泛型 CRUD、驼峰↔下划线映射、`is_deleted` 逻辑删除）+ 每表一个 `XxxDao` + `DBUtil` 管连接 | `dao/` 操作实体层，结构完全一致 |
| `src/service/*Service.java`（8 个 Service，按业务能力命名） | `service/` 业务层 |
| `src/view/`（Swing 界面） | **冻结，不参与本次分工** |
| `src/util/DateUtils.java`、`YuanQiClient.java` | `common/` 工具包；**AI 接口不纳入** |

迁移带来的实质变化只有两件：

1. 原来 `History` 把结果放在**内存**、`ReportWriter` 把结果导成 **CSV/TXT 文件**；现在统一改为**写 MySQL 表**，DAO 层负责全部读写。
2. 原来 `App.cpp`（638 行）把界面和编排混在一起；现在编排收敛到 Service 层，view 层整体冻结。

其余类的业务语义、字段、算法（派号三规则、利特尔法则、双随机流）**保持不变**，只是换了归属与包。

### 1.2 四层职责与硬边界

| 层 | 包 | 职责一句话 | 输入 | 输出 | 明确禁止 |
|---|---|---|---|---|---|
| 实体层 | `com.neu.bank.entity` | 与 MySQL 表 1:1 的数据载体，只有字段、getter/setter 与纯值计算 | 表的一行 | POJO 对象 | 禁止 SQL / JDBC / 业务编排 / 控制台输出 |
| 操作实体层（DAO） | `com.neu.bank.dao` | 每张表一个 Dao，只做 CRUD 与按条件查询 | POJO、主键、查询条件 | POJO / `List<POJO>` / 影响行数 | 禁止跨表业务编排、禁止算统计指标 |
| 业务层（Service） | `com.neu.bank.service` | 用例编排：仿真、统计口径、查询修正、敏感性分析、输入策略 | 上层入参 + Dao 供给的数据 | 结果对象 / 报告 / 落库后的 `run_id` | 禁止直接写 SQL、禁止 `System.out`、禁止依赖 view |
| 前端层（View） | `com.neu.bank.view` | **冻结**：`ReportWriter`、`IView`、`ConsoleView`、`AppController` | Service 的结果 | 控制台 / CSV | 不参与分工、不改动 |
| 公共支撑（横切） | `com.neu.bank.common` | 枚举、时钟、两个手写容器、双随机流（不属于四层，但要有人维护） | — | 算法地基 | 禁止访问数据库 |

**边界裁决口诀**（三人对线时以此为准）：

1. 这个类里能不能出现 `SELECT` / `INSERT`？能 → DAO 层；不能但能出现业务规则 → Service 层；都不能 → 实体层。
2. 换数据库（MySQL → PostgreSQL）要改哪一层？只改 `DBUtil` 与 DAO 实现，实体层与 Service 层不改。
3. 换终端（控制台 → Web）要改哪一层？只改冻结的 view，其余三层不改。

**依赖方向（单向，违反即编译失败）**：

```
view（冻结） ──▶ service ──▶ dao ──▶ entity ──▶ MySQL(bank_sim)
                    │          │         │
                    └──────────┴─────────┴──▶ common（横切，可被各层使用）
```

### 1.3 原类型去向（无遗漏）

对话记录中登记的 30 个类型（含 4 组枚举 / 自由函数）与拆分新增的 4 个类，全部映射如下：

| 原类型 / 原文件 | 新架构归属 | 层 | 人 |
|---|---|---|---|
| `ServiceType`、`typeName/typeCode/typeFullName` | `ServiceType` 枚举 + 静态方法 | common | 甲 |
| `ServiceLimits` | `ServiceLimits`（内嵌于 Config） | 实体层 | 甲 |
| `Clock`、`kMinutesPerDay` | `Clock` 工具类 | common | 甲 |
| `SortedList<T>` | 同名类，事件表 / Top-N 排行 | common | 甲 |
| `SimulationConfig`、`loadConfigFromFile/saveConfigToFile` | `SimulationConfig` 实体 + `ConfigService` | 实体层 / Service 层 | 甲 |
| `InputRecord`、`parseServiceType` | `InputRecord` 实体 | 实体层 | 甲 |
| `InputSource`、`RandomInput`、`FileInput`、`ManualInput` | `InputSource` 策略接口 + 3 个策略实现 | Service 层 | 甲 |
| `Customer`、`CustomerState`、`Window` | `Customer` / `Window` 实体（含状态枚举） | 实体层 | 乙 |
| `Event`、`EventKind`、`EventLess` | `Event` 实体 + 比较器 | 实体层 | 乙 |
| `LinkedQueue<T>` | 同名类，叫号队列 | common | 乙 |
| `Random` | 同名类，到达 / 服务双随机流 | common | 乙 |
| `Bank`（`loadRecords/run/dispatch`…） | `BankService` + `SimulationRunService` | Service 层 | 乙 |
| `SimulationResult`、`WindowSnapshot`、`QueueSample` | 同名实体 | 实体层 | 乙 |
| `TypeStat`、`HourBucket`、`SimulationReport`、`buildReport` | 同名实体 + `StatisticsService` | 实体层 / Service 层 | 丙 |
| `History`（查询 + 3 类人工修正） | `HistoryService` + `HistoryCorrection` 实体 | Service 层 / 实体层 | 丙 |
| `SensitivityAnalyzer`、`SensitivityRow` | `SensitivityService` + `SensitivityRow` 实体 | Service 层 / 实体层 | 丙 |
| `ReportWriter`、`IView`、`ConsoleView`、`AppController` | **冻结，view 层，不分工** | view 层 | — |

新增的 DAO 类（参考项目样式）见第 3、4 节。

---

## 2. 持续存储：MySQL（DataGrip）

库名 `bank_sim`，字符集 `utf8mb4`。用 DataGrip 执行建库：

```sql
CREATE DATABASE IF NOT EXISTS bank_sim DEFAULT CHARACTER SET utf8mb4;
```

### 2.1 实体 ↔ 表对照

| 表 | 对应实体 | 人 | 关键字段（驼峰↔下划线自动映射） |
|---|---|---|---|
| `simulation_config` | `SimulationConfig` | 甲 | `id`、`window_count`、`special_window_count`、`open_minute`、`close_minute`、`general_min/max`、`special_min/max`、`general_arrival_mean`、`special_arrival_mean`、`seed`、`serve_until_empty` |
| `input_record` | `InputRecord` | 甲 | `id`、`run_id`、`arrive_time`、`type`、`duration`、`has_duration` |
| `customer` | `Customer` | 乙 | `id`、`run_id`、`ticket`、`type`、`arrive_time`、`start_time`、`end_time`、`window_id`、`planned_duration`、`state`、`is_deleted` |
| `event` | `Event` | 乙 | `id`、`run_id`、`time`、`seq`、`kind`、`customer_id`、`type` |
| `window` | `Window` / `WindowSnapshot` | 乙 | `id`、`run_id`、`special_capable`、`served_general`、`served_special`、`borrowed_for_general`、`busy_minutes` |
| `queue_sample` | `QueueSample` | 乙 | `id`、`run_id`、`time`、`general_size`、`special_size` |
| `simulation_result` | `SimulationResult` | 乙 | `id`(run_id)、`config_id`、`input_description`、`input_file`、`peak_general/special`、`general_queue_area`、`special_queue_area`、`observation_minutes`、`total_arrived`、`event_log` |
| `simulation_report` | `SimulationReport` | 丙 | `id`、`run_id`、`open/close_minute`、`observation_minutes`、`last_leave_time`、`total_arrived/served/unserved`、`peak_general/special`、`avg_queue_*`、`window_utilization` |
| `type_stat` | `TypeStat` | 丙 | `id`、`run_id`、`category`(general/special/all)、`count`、`sum_wait`、`sum_dwell`、`sum_dwell_sq`、`max/min_*` |
| `hour_bucket` | `HourBucket` | 丙 | `id`、`run_id`、`hour`、`general_count`、`special_count` |
| `sensitivity_row` | `SensitivityRow` | 丙 | `id`、`run_id`、`windows`、`special_windows`、`report_id` |
| `history_correction` | `HistoryCorrection` | 丙 | `id`、`run_id`、`ticket`、`field`、`old_value`、`new_value`、`reason`、`op_time` |

> `run_id` 是所有表的关联键：一次仿真 = 一条 `simulation_result`，其明细按 `run_id` 落在各从表。这替代了原来"内存里只留最近一次结果"的 `History`。

### 2.2 连接与映射约定（照搬参考项目）

- `DBUtil` 提供 `Connection`，`jdbc:mysql://localhost:3306/bank_sim?useSSL=false&serverTimezone=UTC`，账号密码写在配置里，不硬编码在 Dao 中。
- `BaseDao<T, ID>` 定义 `insert / update / deleteById / findById / findAll`；`BaseDaoImpl<T, ID>` 用反射做**驼峰 ↔ 下划线**映射与结果集封装。
- 有 `is_deleted` 字段的表（`customer`）用**逻辑删除**，`deleteById` 实际执行 `UPDATE ... SET is_deleted = 1`。
- `input_record`、`event`、`queue_sample` 采用**批量插入**，由各自 Dao 提供 `batchInsert(List<T>, runId)`。

---

## 3. 分工方式：按功能切片，不按层

按层切（一人一层）的问题在对话记录里已经验证过：层与层是强耦合，一人写完要等另一人接上才能验证，且共享文件必然冲突。因此沿用对话 v2.0 的结论——**按功能切片切，每人在三层都各有一份自己的活**。

### 3.1 每个人是什么类别（明确口径）

| 人 | 功能切片 | **类别** | 一句话职责 | 标志类 |
|---|---|---|---|---|
| **甲** | S1 输入与配置域 | **数据接入 / 参数管理类** | 数据怎么进来、参数怎么定、怎么落库 | `SortedList<T>`、`SimulationConfig`、`ConfigDao` |
| **乙** | S2 仿真与派号域 | **核心算法 / 事务处理类** | 一天营业怎么算出来、结果怎么落库 | `LinkedQueue<T>`、`BankService`、`CustomerDao` |
| **丙** | S3 统计与数据服务域 | **分析查询 / 持久化服务类** | 结果怎么统计、怎么查、怎么改、怎么对比 | `SimulationReport`、`HistoryService`、`ReportDao` |

三类人**不是**"一人一层"，而是每人一条端到端功能链：`自己的实体 → 自己的 Dao → 自己的 Service`。

### 3.2 人 × 层 × 类 任务矩阵（核心）

| 层 | 甲 · S1 输入与配置域 | 乙 · S2 仿真与派号域 | 丙 · S3 统计与数据服务域 |
|---|---|---|---|
| **实体层** | `SimulationConfig`<br>`ServiceLimits`<br>`InputRecord`<br>`ServiceType`(枚举) | `Customer` + `CustomerState`<br>`Event` + `EventKind`/`EventLess`<br>`Window`、`WindowSnapshot`<br>`QueueSample`<br>`SimulationResult` | `SimulationReport`<br>`TypeStat`<br>`HourBucket`<br>`SensitivityRow`<br>`HistoryCorrection` |
| **DAO 层** | `ConfigDao`<br>`InputRecordDao`（含批量插入） | `CustomerDao`（含逻辑删除与人工修正接口）<br>`EventDao`<br>`WindowDao`<br>`QueueSampleDao`<br>`SimulationResultDao` | `ReportDao`<br>`TypeStatDao`<br>`HourBucketDao`<br>`SensitivityRowDao`<br>`HistoryCorrectionDao`<br>**公共**：`BaseDao` / `BaseDaoImpl` / `DBUtil`（丙为文件维护人） |
| **Service 层** | `ConfigService`（读写/校验参数）<br>`InputSourceService`（策略接口）<br>`RandomInputStrategy`<br>`FileInputStrategy`<br>`ManualInputStrategy` | `BankService`（事件驱动仿真、派号三规则、双随机流）<br>`SimulationRunService`（结果批量落库、产出 `run_id`） | `StatisticsService`（buildReport 口径、利特尔法则自校验）<br>`HistoryService`（5 类查询 + 3 类人工修正 + 修正流水）<br>`SensitivityService`（窗口数敏感性对比） |
| **common（横切）** | `Clock`、`SortedList<T>` | `LinkedQueue<T>`、`Random` | — |
| **view 层** | 冻结，不分工 | 冻结，不分工 | 冻结，不分工 |

### 3.3 每人的具体任务与边界

**甲 · 数据接入 / 参数管理类**

- 实体层：把 4 张输入侧表映射成 POJO；`ServiceLimits` 内嵌 `SimulationConfig`，字段只增不改名。
- DAO 层：`ConfigDao` 提供配置快照的读写与版本；`InputRecordDao.batchInsert(records, runId)` 保证一次仿真的大量来客记录一次写入。
- Service 层：`ConfigService.validate()` 负责参数合法性；`InputSourceService` 用策略模式把随机 / 文件 / 人工三种输入统一成 `List<InputRecord>`，文件解析的容错（时长超限截断、非法行告警）保留。
- **甲的边界**：只产出 `SimulationConfig` 与 `List<InputRecord>`，**不跑仿真、不算指标**。

**乙 · 核心算法 / 事务处理类**

- 实体层：客户、事件、窗口、队列采样、仿真结果 5 组实体；`waitTime()` / `dwellTime()` / `EventLess` 稳定排序等纯值计算保留。
- DAO 层：5 个 Dao；`CustomerDao` 额外提供 `findByTicket`、`updateDwell`、`relabelType`、`logicDelete` 四个**冻结接口**，供丙的人工修正调用。
- Service 层：`BankService` 实现事件驱动主循环与派号三规则（特殊号优先 → 空窗口优先 → 特殊窗口跨界回收）、队长积分与峰值；`SimulationRunService` 把结果批量落库并返回 `run_id`。
- **乙的边界**：`BankService.run()` 到产出 `SimulationResult` 为止，**不查库、不统计、不修正**。配置和输入记录以**入参**传入，不回调甲的 Service（避免循环依赖）。

**丙 · 分析查询 / 持久化服务类**

- 实体层：报表 16 字段、分类统计、分时聚合、敏感性行、修正流水 5 组实体。
- DAO 层：5 个业务侧 Dao + **公共 `BaseDao`/`BaseDaoImpl`/`DBUtil`**（丙为唯一维护人，接口冻结后三人只调用不改）。
- Service 层：`StatisticsService.buildReport(result)` 保持原纯函数口径（均值 / 样本标准差 / 分时聚合 / 利特尔法则自校验）；`HistoryService` 保留 5 类查询与 3 类人工修正，并把每次修正写入 `history_correction`；`SensitivityService` 承接原 `compareMenu` 里的 14 次循环，改为批量调 `BankService` 并落库。
- **丙的边界**：只读乙的 `SimulationResult`，**不修改仿真算法**；对 `customer` 表的写操作只能走乙冻结的 `CustomerDao` 四个接口。

### 3.4 工作量均衡说明

按对话记录的加权口径（原始行数 × 难度系数）：容器与事件驱动算法系数 1.5，SQL/批量写入 1.2，报表格式化 0.8。甲的表少但含配置版本管理与批量写入，乙的算法最难，丙的 Dao 数量最多且承担公共基类，三者加权后偏差控制在 ±10% 内。若实测甲偏轻，把 `EventDao` 调剂给甲（事件日志属于输入侧日志），不改变切片边界。

---

## 4. 完整类清单（层 / 人 / 核心属性 / 核心方法）

> 类名沿用原工程真实类名；「新」表示本次按四层架构新增；view 层类冻结不列。

### 4.1 实体层

| 类 | 人 | 核心属性 | 核心方法 |
|---|---|---|---|
| `SimulationConfig` | 甲 | `windowCount, specialWindowCount, openMinute, closeMinute, limits, generalArrivalMean, specialArrivalMean, seed, serveUntilEmpty` | `validate()`, `summary()` |
| `ServiceLimits` | 甲 | `generalMin/Max, specialMin/Max` | `maxFor(t)`, `minFor(t)` |
| `InputRecord` | 甲 | `arriveTime, type, duration, hasDuration` | `parseServiceType(text)` |
| `Customer` | 乙 | `id, ticket, type, arriveTime, startTime, endTime, windowId, plannedDuration, state` | `served()`, `waitTime()`, `dwellTime()` |
| `Event` | 乙 | `time, seq, kind, customerId, type` | `EventLess.operator()`（时间升序 + 序号稳定） |
| `Window` | 乙 | `id, specialCapable, current, startTime, plannedDuration, busyMinutes, servedGeneral/Special, borrowedForGeneral` | `assign()`, `release()`, `canServe()`, `idle()` |
| `WindowSnapshot` | 乙 | `id, specialCapable, servedGeneral/Special, borrowedForGeneral, busyMinutes` | — |
| `QueueSample` | 乙 | `time, generalSize, specialSize` | — |
| `SimulationResult` | 乙 | `config, customers[], windows[], queueTimeline[], eventLog, inputDescription, inputFile, peakGeneral/Special, generalQueueArea, specialQueueArea, observationMinutes, totalArrived` | — |
| `TypeStat` | 丙 | `count, sumWait, sumDwell, sumDwellSq, maxWait, maxDwell, minDwell` | `add(c)`, `avgWait()`, `avgDwell()`, `sdDwell()` |
| `HourBucket` | 丙 | `hour, generalCount, specialCount` | `total()` |
| `SimulationReport` | 丙 | 16 字段（含 `general/special/all` 三个 `TypeStat`、`windows[]`、`hourly[]`） | — |
| `SensitivityRow` | 丙 | `windows, specialWindows, report` | — |
| `HistoryCorrection`（新） | 丙 | `id, runId, ticket, field, oldValue, newValue, reason, opTime` | — |

枚举 `ServiceType`(甲)、`CustomerState`/`EventKind`(乙) 随所属实体一并归属。

### 4.2 DAO 层

| 类 | 人 | 核心方法 |
|---|---|---|
| `BaseDao<T,ID>`（新） | 丙 | `insert`, `update`, `deleteById`, `findById`, `findAll` |
| `BaseDaoImpl<T,ID>`（新） | 丙 | 泛型 CRUD、驼峰↔下划线反射映射、`is_deleted` 逻辑删除 |
| `DBUtil`（新） | 丙 | `getConnection()`（MySQL `bank_sim`） |
| `ConfigDao` / `InputRecordDao`（新） | 甲 | `findLatest()`, `batchInsert(records, runId)` |
| `CustomerDao` / `EventDao` / `WindowDao` / `QueueSampleDao` / `SimulationResultDao`（新） | 乙 | `findByTicket`, `updateDwell`, `relabelType`, `logicDelete`, `batchInsert`, `findByRunId` |
| `ReportDao` / `TypeStatDao` / `HourBucketDao` / `SensitivityRowDao` / `HistoryCorrectionDao`（新） | 丙 | `findByRunId`, `saveReport`, `listCorrections`, `findTopByDwell` |

所有具体 Dao **继承** `BaseDaoImpl<T, Integer>`（UML 泛化关系），这与参考项目完全一致。

### 4.3 Service 层

| 类 | 人 | 核心方法 |
|---|---|---|
| `ConfigService` | 甲 | `load()`, `save(cfg)`, `validate(cfg)` |
| `InputSourceService`（接口） | 甲 | `describe()`, `prepare(cfg) → List<InputRecord>` |
| `RandomInputStrategy` / `FileInputStrategy` / `ManualInputStrategy` | 甲 | `prepare()`（泊松到达 / CSV 解析容错 / 逐条录入） |
| `BankService` | 乙 | `loadRecords(records)`, `run() → SimulationResult`；私有 `scheduleArrivals`, `handleArrival`, `handleDeparture`, `dispatch`, `assignTo`, `drawDuration`, `integrateQueues`, `recordQueueSample` |
| `SimulationRunService` | 乙 | `runAndPersist(cfg, records) → runId` |
| `StatisticsService` | 丙 | `buildReport(result) → SimulationReport`, `checkLittleLaw(report)` |
| `HistoryService` | 丙 | `findByTicket`, `findById`, `findByType`, `findByWindow`, `topByDwell`, `pending`, `correctDwell`, `relabelType`, `removeRecord` |
| `SensitivityService` | 丙 | `runRange(minW, maxW) → List<SensitivityRow>` |

### 4.4 common（横切，不计入四层）

| 类 | 人 | 核心方法 |
|---|---|---|
| `Clock` | 甲 | `format(min)`, `formatHM(min)`, `parse(text)` |
| `SortedList<T>` | 甲 | `insert(v, less)`（稳定插入）, `front()`, `popFront()`, `truncate(n)`, `forEach()`, `clear()` |
| `LinkedQueue<T>` | 乙 | `push`, `pop`, `front`, `empty`, `size`, `forEach`, `removeIf`, `clear` |
| `Random` | 乙 | `uniform(a,b)`, `exponential(mean)`（到达 / 服务两条独立流） |

---

## 5. 类之间的供需关系

「供需」= 一个类**提供（provides）**什么数据 / 接口，另一个类**需要（requires）**什么。供需分两种：**值传递**（给数据，不产生调用依赖）与**接口调用**（产生编译期依赖）。把两者分开，是保证三层无环的关键。

### 5.1 数据供需链（值传递，无调用依赖）

| 供给方（人） | 提供 supply | 需求方（人） | 需要它做什么 |
|---|---|---|---|
| `ConfigService`（甲） | `SimulationConfig` 参数快照 + `validate()` | `BankService`（乙）、`InputSourceService`（甲） | 窗口数、时限、随机种子；输入生成的边界 |
| `InputSourceService`（甲） | `List<InputRecord>`（三种策略归一） | `BankService`（乙） | 仿真唯一的来客数据入口 |
| `BankService`（乙） | `SimulationResult`（`Customer[]` / `Event[]` / `QueueSample[]` / `eventLog`） | `StatisticsService`、`HistoryService`、`SensitivityService`（丙） | 统计、查询、对比的唯一数据来源 |
| `SimulationRunService`（乙） | 落库后的 `runId` + 各组明细表 | 丙的全部 Service | 按 `run_id` 关联读取持久化结果 |
| `StatisticsService`（丙） | `SimulationReport`（`TypeStat` / `HourBucket` / 平均队长 / 窗口利用率） | `HistoryService`、`SensitivityService`（丙）；view（冻结） | 报表与对比数据 |
| `HistoryService`（丙） | 查询结果 + `List<HistoryCorrection>` | view（冻结） | 查询与人工修正展示 |
| 实体层（全体） | POJO 值对象 | DAO 层（映射）、Service 层（计算） | 数据载体，只读传递 |
| `common`（甲/乙） | `SortedList`（事件表 / Top-N）、`LinkedQueue`（叫号队列）、`Random`（双流）、`Clock` | `BankService`（乙）、`StatisticsService`（丙） | 算法地基 |

### 5.2 接口供需链（调用依赖）

| 需求方 | 需要的接口 | 供给方 | 约束 |
|---|---|---|---|
| 所有具体 Dao | 泛型 CRUD / 字段映射 / 连接 | `BaseDaoImpl`、`DBUtil`（丙） | 继承复用，**接口冻结后不得改签名** |
| 甲/乙/丙 的 Service | `insert / batchInsert / findByRunId` 等 | 各自的 Dao | Service 只能通过 Dao 访问数据库 |
| `HistoryService`（丙） | `findByTicket`, `updateDwell`, `relabelType`, `logicDelete` | `CustomerDao`（乙） | **唯一跨切片 DAO 调用点**，四个方法签名由乙冻结，丙只调用 |
| `SensitivityService`（丙） | `run(cfg, records)` | `BankService`（乙） | 循环 14 次，每次传参不同窗口数 |
| view（冻结） | 各 Service 的结果对象 | 甲 / 乙 / 丙 的 Service | 本次不改动 |

### 5.3 依赖规则（可编译性即约束）

1. **同向**：`service → dao → entity`，`entity` 不依赖任何上层；`common` 可被各层使用，但 `common` 不依赖任何层。
2. **Service 之间无环**：甲供给数据给乙通过**入参传递**而非方法调用；丙调用乙（`BankService.run`）与乙的 Dao；乙不反向调用甲、丙。因此 Service 层依赖图为 DAG：`甲(值) → 乙 → 丙`，且 `丙 → 乙`。
3. **DAO 层不可跨层上溯**：Dao 只能返回 POJO，不能返回 `SimulationReport`，也不能调用 Service。
4. **实体层字段冻结**：一旦三人确认字段清单，只增不改名；改名必须三方同步，否则 Dao 的反射映射整体失效。

---

## 6. 防冲突协议

按功能切片后，三个人仍会碰到同一批公共文件。照搬对话 v2.0 的「一类三文件」思路，改为**先冻结、后按人分文件**：

| 共享文件 | 处理方式 | 维护人 |
|---|---|---|
| `BaseDao` / `BaseDaoImpl` / `DBUtil` | 接口一次冻结，三人只调用不修改 | 丙 |
| 实体类字段清单 | 三方签字冻结，只增不改名 | 各实体所属人 |
| `CustomerDao` 的 4 个修正接口 | 签名冻结，乙实现、丙调用 | 乙 |
| `pom.xml` / 建表 SQL 脚本 | 新增表先在群里登记，由一人统一加进脚本 | 丙 |
| `view/` 全部文件 | 冻结，本次任何人不得修改 | — |

新增文件命名统一为 `Xxx.java` 放在对应包下；每人只提交自己切片内的文件，避免同文件并发修改。

---

## 7. 覆盖性校验

- **原类型**：30 个类型（含 4 组枚举 / 自由函数）全部在第 1.3 节有归属；view 层 4 个类（`ReportWriter` / `IView` / `ConsoleView` / `AppController`）明确冻结不计入分工。
- **新增类**：`BaseDao`、`BaseDaoImpl`、`DBUtil`、12 个具体 Dao、`HistoryCorrection` 及 10 个 Service 类（含 3 个输入策略），全部落在三层矩阵中且只出现一次。
- **三人无遗漏、无重复**：实体层 17 个类（14 个表映射实体 + 3 组枚举 / 比较器）、DAO 层 15 个类（12 个具体 Dao + 3 个公共基类）、Service 层 10 个类、common 4 个类，逐项归属唯一；每人至少覆盖三层各 2 个以上类。
- **AI 接口**：参考项目的 `YuanQiClient` / `AiAssistantPanel` 未纳入任何一层。
- **view 层**：未分配任何任务。

---

## 8. 交付物

| 文件 | 内容 |
|---|---|
| `01_四层架构与人员归属图.png` | 四层泳道 + MySQL + 颜色标人 + 依赖箭头 |
| `02_完整类图.png` | UML 类图：类名 / 核心属性 / 核心方法 / 所属层 / 所属人 / 继承与关联关系 |
| `03_类间供需关系图.png` | provides / requires 供需链，标注每条边供给的内容 |
| `bank-sim_四层架构与三人分工方案.md` | 本文档 |
