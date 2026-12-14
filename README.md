# 银行排队仿真（大一版）

这是 `E:\dscowork\neu-ds` 的**同架构重写版**：四层结构、类名、命名空间、接口签名、Dao 分层、模板容器全部照原样保留，只把代码换成"刚学完 C 语言 / C++ 基础语法"就能看懂、能自己默写出来的写法。

原工程一个文件都没动，仍然是 `E:\dscowork\neu-ds`。

---

## 一、怎么编译

三种方式随便挑一种，Windows 上推荐第一种。

**1. 双击 `build.bat`**（最省事，已经配好 MinGW 路径）

```bat
build.bat
```

**2. 手敲一行 g++**（在项目根目录下）

```bash
g++ -std=c++17 -Wall -Wextra -g -I. main.cpp ^
    common/Random.cpp common/Clock.cpp dao/DBUtil.cpp ^
    service/ConfigService.cpp service/RandomInputStrategy.cpp ^
    service/FileInputStrategy.cpp service/ManualInputStrategy.cpp ^
    service/BankService.cpp service/SimulationRunService.cpp ^
    service/StatisticsService.cpp service/HistoryService.cpp ^
    service/SensitivityService.cpp ^
    -o build/neu_ds.exe
```

**3. CMake**

```bash
cmake -S . -B build-cmake
cmake --build build-cmake
```

跑起来（Windows 控制台先 `chcp 65001`，否则中文是乱码）：

```bash
chcp 65001
build\neu_ds.exe
```

---

## 二、目录结构（和原工程一一对应）

```
neu-ds-freshman/
├── entity/          实体层：只有数据，没有逻辑
│   ├── Enums.h           业务类型 / 客户状态 / 事件种类 / 窗口类型
│   ├── ServiceLimits.h   各种枚举转换和上限常量
│   ├── SimulationConfig.h 仿真参数
│   ├── InputRecord.h     一条来客记录（输入）
│   ├── Customer.h        一位客户（仿真中）
│   ├── Window.h          一个窗口（仿真中）
│   ├── WindowSnapshot.h  窗口的某一刻快照（输出）
│   ├── QueueSample.h     某一刻的队列长度（输出）
│   ├── Event.h           事件日志 + EventLess 比较器
│   ├── SimulationResult.h 一次仿真的全部原始数据
│   ├── TypeStat.h        按业务类型的统计（三行：一般 / 特殊 / 总体）
│   ├── HourBucket.h      按小时的客流桶
│   ├── SimulationReport.h 报表（统计层算出来的成品）
│   ├── SensitivityRow.h  敏感性分析的一行
│   └── HistoryCorrection.h 人工修正的审计流水
├── common/          横切：谁都能用的基础设施
│   ├── LinkedQueue.h     手写链式队列（模板）
│   ├── SortedList.h      手写有序链表（模板）
│   ├── Random.h/.cpp     xorshift64* 伪随机数
│   └── Clock.h/.cpp      分钟数 ↔ "08:30" 互转
├── dao/             数据访问层
│   ├── DBUtil.h/.cpp     连接 / 执行 / 查询 / SQL 日志
│   ├── BaseDao.h         抽象基类（5 个纯虚函数）
│   ├── BaseDaoImpl.h     通用实现（增删改查都能复用）
│   └── 12 个具体 Dao      每张表一个
├── service/         业务层
│   ├── SimTuning.h       所有魔法数字集中放这儿
│   ├── InputSourceService.h  输入来源抽象类
│   ├── RandomInputStrategy  随机生成来客
│   ├── FileInputStrategy    CSV 读来客
│   ├── ManualInputStrategy  手敲来客
│   ├── ConfigService       读配置 / 存配置 / 校验
│   ├── BankService         核心仿真（逐分钟推进）
│   ├── SimulationRunService 仿真 + 落库一条龙
│   ├── StatisticsService   算报表 + 利特尔法则校验
│   ├── HistoryService      历史查询 + 人工修正
│   └── SensitivityService  改窗口数重跑，看指标怎么变
├── sql/schema.sql   12 张表的建表语句（原样搬过来）
├── data/            配置文件与样例 CSV
├── tests/           两个自检程序
├── docs/            原来那几张设计图和说明（原样搬过来）
├── main.cpp         演示程序：7 步跑完全流程
├── CMakeLists.txt
├── Makefile
└── build.bat
```

依赖方向是单向的，不许反过来 include：

```
main ─▶ service ─▶ dao ─▶ entity
          └────────┴───────▶ common
```

---

## 三、数据库：没删，12 张表全在

`sql/schema.sql` 是原封不动搬过来的，12 张表一张不少：

`simulation_config`、`input_record`、`customer`、`event`、`window`、`queue_sample`、
`simulation_result`、`simulation_report`、`type_stat`、`hour_bucket`、`sensitivity_row`、`history_correction`

开关也保留了，和原工程完全一样：

```bash
# 默认：内存后端，不用装 MySQL 也能跑
cmake -S . -B build-cmake

# 打开真 MySQL（需要先装 MySQL 8.0 + 建库）
cmake -S . -B build-cmake -DNEU_DS_USE_MYSQL=ON
cmake --build build-cmake
```

`dao/DBUtil.cpp` 里 `#ifdef NEU_DS_USE_MYSQL` 那一段的调用顺序和原版一致：
`mysql_init` → `mysql_real_connect` → `SET NAMES utf8mb4` → `mysql_query` →
`mysql_store_result` → `mysql_fetch_fields` / `mysql_fetch_row` → `mysql_insert_id`。
没开宏的时候 `execute()` 返回 true、`query()` 返回空表，程序照样往下跑。

**一处小改动**：原工程 12 个 Dao 里只有 5 个写了 `toRow / fromRow`（Report、TypeStat、HourBucket、
SensitivityRow、HistoryCorrection），其余 7 个表在 MySQL 下其实是写不进数据的。这次把 12 张表的
映射全部补齐了，数据库才真的能用。接口一个没改，只是把空着的实现填上。

---

## 四、和原工程比，差在哪

| 项目 | 原工程 | 这一版 |
|---|---|---|
| 语言标准 | C++17，用了不少新特性 | 编译还是 `-std=c++17`，但只是为了 `std::optional`；代码本身是 C 风格的 C++ |
| lambda / 回调 | `forEach`、`removeIf` 收函数对象 | 全部删掉，改成自己写 `for` 循环 |
| `auto` / range-for | 有 | 一个都没有 |
| 智能指针 | — | 没有，全是栈对象和裸指针 |
| `std::sort` | 有 | 没有，手写插入排序 |
| `static_cast` | 有 | 没有，用 `(int)x` 这种老式转换 |
| 成员初始化列表 | 有 | 没有，构造函数里一句一句赋值 |
| 匿名 namespace | 有 | 没有，文件内辅助函数用 `static` |
| 嵌套 namespace | `namespace neu::bank` | 逐层写 `namespace neu { namespace bank {` |
| 容器 | `std::vector` + 各种算法 | `std::vector` 只当数组用，队列和有序表全手写 |
| 魔法数字 | 散落在 cpp 里 | 集中到 `service/SimTuning.h`，每个都有注释说明来历 |
| 注释 | 少量 | 每个类、每个函数、每段关键逻辑都有中文注释 |

**保持不变**：四层结构、全部类名与文件名、命名空间层级、每个 public 方法的签名、
`BaseDao<T,ID>` 的 5 个纯虚函数、`BaseDaoImpl` 的 protected 钩子、12 个 Dao 的类名、
`BankService(cfg)` / `loadRecords()` / `run()`、`SimulationRunService::runAndPersist()`、
`StatisticsService` 两个 `buildReport` 重载和 `checkLittleLaw`、
`HistoryService` 的 10 个方法、`SensitivityService::kDefaultSampleSize`、MySQL 开关与建表脚本。

唯一"看起来少了"的：`SortedList` 去掉了 `Less` 模板参数和 `forEach/removeIf`，改成要求元素支持
`operator<`（给 `Event` 和 `InputRecord` 各加了一个）。这是为了不用 lambda，排序规则仍然一样。

---

## 五、跑出来是什么样

```
========== 银行排队仿真（大一版） ==========

[0] 存储后端：内存（没开 NEU_DS_USE_MYSQL 或没装 MySQL）
[1] 配置：窗口=4(特殊1) 营业=480~900 seed=20261209
[2] 来客：271 人（随机生成（泊松到达））
    事件 813 条，队列采样 439 个，窗口 4 个

[3] 报表：
  营业时间      : 08:00 ~ 15:19（观测 439 分钟）
  到达 / 办结   : 271 人 / 271 人（未办 0 人）
  平均等待      : 一般 0.0987124 分钟，特殊 7.34211 分钟，总体 1.11439 分钟
  ...
    利特尔法则校验：通过（L 与 λW 的误差在 15% 以内）

[4] 仿真结果已落库，runId = 1
[5] 历史查询与人工修正：... 审计流水 1 条
[6] 敏感性分析（2~5 个窗口，每轮 200 人）：
      窗口 2 个：平均等待 24.745 分钟 ...
      窗口 5 个：平均等待 1.245 分钟 ...
[7] 本次一共生成 SQL / 说明 25 条（内存后端，只记录不执行）
```

两个自检程序（`tests/`）：

```bash
build\test_layers.exe   # 测每一层的小零件：链表、队列、随机数、时间、实体、空报表
build\test_sheng.exe    # 测业务算法：手算好的报表数字、Dao 读回、历史修正、敏感性
```

`test_sheng.exe` 里用的是能手算的小例子（3 个客户，等待 3 / 1 分钟，逗留 26/3 分钟），
算错一位就对不上，适合答辩时现场演示。

---

## 六、想改参数的话

改 `data/sim_config.txt` 就行，一行一个键：

```ini
windowCount        = 4      # 窗口总数
specialWindowCount = 1      # 其中几个是特殊业务窗口
openMinute         = 480    # 开门时间（480 = 08:00）
closeMinute        = 900    # 关门时间（900 = 15:00）
generalArrivalMean = 1.8    # 一般客户平均多久来一个（分钟）
specialArrivalMean = 9      # 特殊客户平均多久来一个（分钟）
seed               = 20261209  # 随机种子，同一个种子跑出来的结果完全一样
serveUntilEmpty    = 1      # 关门后是否把剩下的客户办完
generalMin/Max     = 1 / 5  # 一般业务办理时长的范围
specialMin/Max     = 1 / 15 # 特殊业务办理时长的范围
```