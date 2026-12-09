// test_main.cpp —— 单元测试（自建轻量断言框架，不依赖 GoogleTest）
//
// 覆盖：数据结构、时间换算、配置校验、仿真不变量、调度规则、统计正确性、
//       利特尔法则（模型自校验）、查询与更新。
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bank/Bank.h"
#include "bank/Config.h"
#include "bank/History.h"
#include "bank/InputSource.h"
#include "bank/LinkedQueue.h"
#include "bank/SortedList.h"
#include "bank/Statistics.h"

using namespace bank;

static int g_pass = 0;
static int g_fail = 0;
static std::string g_case;

#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (cond) {                                                                  \
            ++g_pass;                                                                \
        } else {                                                                     \
            ++g_fail;                                                                \
            std::cout << "  [FAIL] " << g_case << "  L" << __LINE__ << ": " #cond     \
                      << "\n";                                                       \
        }                                                                            \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                        \
    do {                                                                             \
        double va = (a), vb = (b);                                                   \
        if (std::fabs(va - vb) <= (eps)) {                                           \
            ++g_pass;                                                                \
        } else {                                                                     \
            ++g_fail;                                                                \
            std::cout << "  [FAIL] " << g_case << "  L" << __LINE__ << ": " #a "="    \
                      << va << " vs " #b "=" << vb << " (eps " << (eps) << ")\n";    \
        }                                                                            \
    } while (0)

namespace {

InputRecord rec(double arrive, ServiceType type, double dur) {
    InputRecord r;
    r.arriveTime = arrive;
    r.type = type;
    r.hasDuration = dur > 0;
    r.duration = dur;
    return r;
}

SimulationConfig cfgOf(int windows, int special) {
    SimulationConfig c;
    c.windowCount = windows;
    c.specialWindowCount = special;
    c.openMinute = 9 * 60;
    c.closeMinute = 17 * 60;
    c.limits.generalMin = 1;
    c.limits.generalMax = 5;
    c.limits.specialMin = 3;
    c.limits.specialMax = 15;
    c.serveUntilEmpty = true;
    return c;
}

SimulationResult runManual(const SimulationConfig& c, const std::vector<InputRecord>& recs) {
    Bank bank(c);
    bank.loadRecords(recs, "测试注入");
    return bank.run();
}

const Customer* ticket(const SimulationResult& r, const std::string& t) {
    for (const Customer& c : r.customers) {
        if (c.ticket == t) return &c;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
void testSortedList() {
    g_case = "SortedList 有序插入";
    SortedList<int> list;
    auto less = [](int a, int b) { return a < b; };
    int data[] = {5, 1, 9, 3, 7, 3, 0};
    for (int v : data) list.insert(v, less);
    CHECK(list.size() == 7);

    std::vector<int> got;
    list.forEach([&got](int v) { got.push_back(v); });
    std::vector<int> expect = {0, 1, 3, 3, 5, 7, 9};
    CHECK(got == expect);
    CHECK(list.front() == 0);
    CHECK(list.popFront() == 0);
    CHECK(list.size() == 6);

    g_case = "SortedList 稳定性（同键保持入表顺序）";
    struct Item {
        int key;
        int tag;
    };
    SortedList<Item> sl;
    auto byKey = [](const Item& a, const Item& b) { return a.key < b.key; };
    sl.insert(Item{1, 10}, byKey);
    sl.insert(Item{1, 11}, byKey);
    sl.insert(Item{0, 20}, byKey);
    sl.insert(Item{1, 12}, byKey);
    std::vector<int> tags;
    sl.forEach([&tags](const Item& it) { tags.push_back(it.tag); });
    std::vector<int> expectTags = {20, 10, 11, 12};
    CHECK(tags == expectTags);

    g_case = "SortedList 截断 Top-N";
    SortedList<int> rank;
    auto greater = [](int a, int b) { return a > b; };
    for (int v : {4, 8, 1, 9, 3, 7}) rank.insert(v, greater);
    rank.truncate(3);
    std::vector<int> top;
    rank.forEach([&top](int v) { top.push_back(v); });
    std::vector<int> expectTop = {9, 8, 7};
    CHECK(top == expectTop);
    CHECK(rank.size() == 3);
}

void testLinkedQueue() {
    g_case = "LinkedQueue FIFO";
    LinkedQueue<int> q;
    CHECK(q.empty());
    for (int i = 1; i <= 5; ++i) q.push(i);
    CHECK(q.size() == 5);
    CHECK(q.front() == 1);
    CHECK(q.pop() == 1);
    CHECK(q.pop() == 2);
    q.push(6);
    CHECK(q.size() == 4);

    g_case = "LinkedQueue removeIf";
    std::size_t removed = q.removeIf([](int v) { return v % 2 == 0; });
    CHECK(removed == 2); // 删掉 4、6
    CHECK(q.size() == 2);
    CHECK(q.front() == 3);
    CHECK(q.pop() == 3);
    CHECK(q.pop() == 5);
    CHECK(q.empty());

    g_case = "LinkedQueue 清空后复用";
    q.push(42);
    CHECK(q.size() == 1 && q.front() == 42);
    q.clear();
    CHECK(q.empty());
}

void testClockAndConfig() {
    g_case = "Clock 解析与格式化";
    CHECK_NEAR(Clock::parse("09:30"), 570.0, 1e-9);
    CHECK_NEAR(Clock::parse("9:30:30"), 570.5, 1e-9);
    CHECK_NEAR(Clock::parse("600"), 600.0, 1e-9);
    CHECK(Clock::parse("abc") < 0);
    CHECK(Clock::format(570.0) == "09:30:00");
    CHECK(Clock::formatHM(1020.0) == "17:00");

    g_case = "SimulationConfig 校验";
    SimulationConfig c;
    CHECK(c.validate().empty());
    c.windowCount = 0;
    CHECK(!c.validate().empty());
    c = SimulationConfig();
    c.specialWindowCount = 99;
    CHECK(!c.validate().empty());
    c = SimulationConfig();
    c.closeMinute = c.openMinute - 60;
    CHECK(!c.validate().empty());
    c = SimulationConfig();
    c.limits.generalMin = 9;
    c.limits.generalMax = 5;
    CHECK(!c.validate().empty());

    g_case = "配置文件读写往返";
    SimulationConfig src = cfgOf(5, 2);
    src.seed = 777;
    std::string err;
    const std::string path = "tmp_test_config.txt";
    CHECK(saveConfigToFile(path, src, &err));
    SimulationConfig dst;
    CHECK(loadConfigFromFile(path, dst, &err));
    CHECK(dst.windowCount == 5);
    CHECK(dst.specialWindowCount == 2);
    CHECK(dst.seed == 777);
    CHECK_NEAR(dst.openMinute, 540, 1e-9);
    CHECK_NEAR(dst.limits.specialMax, 15, 1e-9);
    std::remove(path.c_str());
}

void testFileInput() {
    g_case = "文件输入解析（含表头 / 注释 / 非法行）";
    const std::string path = "tmp_test_customers.csv";
    {
        std::ofstream out(path.c_str());
        out << "# 到达时间,类别,办理时长\n";
        out << "time,type,duration\n";
        out << "09:00:00,G,4\n";
        out << "09:01:30,S,12\n";
        out << "09:02:00,一般\n";
        out << "09:03:00,unknown,5\n";
        out << "bad-line\n";
    }
    std::vector<InputRecord> records;
    std::vector<std::string> warnings;
    std::string err;
    bool ok = FileInput::parseFile(path, records, warnings, &err);
    CHECK(ok);
    CHECK(records.size() == 3);          // 表头与两行非法数据被跳过
    CHECK(!warnings.empty());
    CHECK(records[0].type == ServiceType::General);
    CHECK_NEAR(records[0].arriveTime, 540, 1e-9);
    CHECK(records[0].hasDuration);
    CHECK_NEAR(records[0].duration, 4, 1e-9);
    CHECK(records[1].type == ServiceType::Special);
    CHECK(records[2].type == ServiceType::General);
    CHECK(!records[2].hasDuration);
    std::remove(path.c_str());

    g_case = "文件时长超限自动截断";
    const std::string path2 = "tmp_test_overflow.csv";
    {
        std::ofstream out(path2.c_str());
        out << "09:00:00,S,30\n";
    }
    FileInput src(path2);
    std::vector<InputRecord> recs2;
    std::vector<std::string> warns2;
    CHECK(src.prepare(cfgOf(2, 1), recs2, warns2, &err));
    CHECK(recs2.size() == 1);
    CHECK_NEAR(recs2[0].duration, 15, 1e-9); // 截断到特殊业务上限
    CHECK(!warns2.empty());
    std::remove(path2.c_str());
}

void testBasicSingleCustomer() {
    g_case = "单客户零等待（09:00 到达，办理 5 分钟）";
    SimulationResult r = runManual(cfgOf(2, 1), {rec(540, ServiceType::General, 5)});
    const Customer* c = ticket(r, "G001");
    CHECK(c != nullptr);
    CHECK(c->served());
    CHECK_NEAR(c->arriveTime, 540, 1e-9);
    CHECK_NEAR(c->startTime, 540, 1e-9);
    CHECK_NEAR(c->endTime, 545, 1e-9);
    CHECK_NEAR(c->waitTime(), 0, 1e-9);
    CHECK_NEAR(c->dwellTime(), 5, 1e-9);
    CHECK(c->windowId == 2); // 一般业务优先走普通窗口
    CHECK(r.windows.size() == 2);
    CHECK(r.windows[0].specialCapable);
    CHECK(!r.windows[1].specialCapable);
}

void testSpecialWindowBorrowing() {
    g_case = "需求(4)：特殊窗口空闲时代办一般业务";
    // 1 个特殊窗口 + 1 个普通窗口，两位一般业务同时到达
    SimulationResult r =
        runManual(cfgOf(2, 1), {rec(540, ServiceType::General, 5), rec(540, ServiceType::General, 5)});
    CHECK(r.customers.size() == 2);
    int onSpecial = 0;
    for (const Customer& c : r.customers) {
        if (c.windowId == 1) ++onSpecial;
    }
    CHECK(onSpecial == 1);
    CHECK(r.windows[0].borrowedForGeneral == 1);
    CHECK(r.windows[1].servedGeneral == 1);
    // 两位都在 09:00 立刻办理，无排队
    CHECK_NEAR(r.generalQueueArea, 0, 1e-9);
}

void testSpecialPriority() {
    g_case = "特殊业务优先于一般业务（防止特殊号被饿死）";
    // 仅 1 个特殊窗口：09:00 一般A(5)，09:02 特殊B(3)，09:03 一般C
    SimulationResult r = runManual(cfgOf(1, 1), {rec(540, ServiceType::General, 5),
                                                 rec(542, ServiceType::Special, 3),
                                                 rec(543, ServiceType::General, 5)});
    const Customer* a = ticket(r, "G001");
    const Customer* b = ticket(r, "S001");
    const Customer* c = ticket(r, "G002");
    CHECK(a && b && c);
    CHECK_NEAR(a->startTime, 540, 1e-9);
    CHECK_NEAR(a->endTime, 545, 1e-9);
    CHECK_NEAR(b->startTime, 545, 1e-9); // 窗口一空，特殊号先上
    CHECK_NEAR(b->endTime, 548, 1e-9);
    CHECK_NEAR(c->startTime, 548, 1e-9); // 一般号排在其后
    CHECK_NEAR(c->waitTime(), 5, 1e-9);
}

void testStatistics() {
    g_case = "分类统计：人数 / 平均等候 / 平均逗留";
    // 窗口：2 个（1 特殊 + 1 普通）
    //  S 09:00 特殊 3 分钟 -> 特殊窗口 09:00-09:03，逗留 3
    //  A 09:00 一般 5 分钟 -> 普通窗口 09:00-09:05，逗留 5
    //  B 09:01 一般 5 分钟 -> 两窗口均忙需排队，09:03 特殊窗口空出后办理，逗留 7
    SimulationResult r = runManual(cfgOf(2, 1), {rec(540, ServiceType::Special, 3),
                                                 rec(540, ServiceType::General, 5),
                                                 rec(541, ServiceType::General, 5)});
    SimulationReport rep = buildReport(r);
    CHECK(rep.totalArrived == 3);
    CHECK(rep.totalServed == 3);
    CHECK(rep.unserved == 0);
    CHECK(rep.general.count == 2);
    CHECK(rep.special.count == 1);
    CHECK_NEAR(rep.general.avgDwell(), 6.0, 1e-6);   // (5 + 7) / 2
    CHECK_NEAR(rep.general.avgWait(), 1.0, 1e-6);    // (0 + 2) / 2
    CHECK_NEAR(rep.general.maxDwell, 7.0, 1e-6);
    CHECK_NEAR(rep.special.avgDwell(), 3.0, 1e-6);
    CHECK_NEAR(rep.all.avgDwell(), 5.0, 1e-6);       // 15 / 3
    CHECK(rep.peakGeneral == 1); // 09:01-09:03 期间 B 在排队
    CHECK(rep.windows.size() == 2);
    // 特殊窗口：3 分钟特殊业务 + 5 分钟代办的普通业务
    CHECK_NEAR(rep.windows[0].busyMinutes, 8.0, 1e-6);
}

void testInvariants() {
    g_case = "仿真不变量（随机 4 窗口、一天客流）";
    SimulationConfig c = cfgOf(4, 1);
    c.generalArrivalMean = 2.5;
    c.specialArrivalMean = 10;
    c.seed = 12345;

    RandomInput src;
    std::vector<InputRecord> records;
    std::vector<std::string> warns;
    std::string err;
    CHECK(src.prepare(c, records, warns, &err));
    CHECK(records.size() > 50);

    SimulationResult r = runManual(c, records);
    CHECK(r.customers.size() == records.size());

    bool orderOk = true, durOk = true, ticketOk = true;
    for (const Customer& cu : r.customers) {
        if (!cu.served()) continue;
        if (cu.startTime < cu.arriveTime - 1e-9) orderOk = false;
        if (cu.endTime < cu.startTime - 1e-9) orderOk = false;
        double d = cu.endTime - cu.startTime;
        double lo = c.limits.minFor(cu.type) - 0.05;
        double hi = c.limits.maxFor(cu.type) + 0.05;
        if (d < lo || d > hi) durOk = false;
        if (cu.ticket.rfind(typeCode(cu.type), 0) != 0) ticketOk = false;
    }
    CHECK(orderOk);
    CHECK(durOk);
    CHECK(ticketOk);

    // 同一窗口的服务区间不得重叠（否则说明窗口被重复占用）
    std::vector<std::vector<std::pair<double, double>>> spans(
        static_cast<std::size_t>(c.windowCount) + 1);
    for (const Customer& cu : r.customers) {
        if (cu.served()) spans[cu.windowId].push_back({cu.startTime, cu.endTime});
    }
    bool noOverlap = true;
    for (std::size_t w = 1; w < spans.size(); ++w) {
        auto v = spans[w];
        std::sort(v.begin(), v.end());
        for (std::size_t i = 1; i < v.size(); ++i) {
            if (v[i].first < v[i - 1].second - 1e-9) noOverlap = false;
        }
    }
    CHECK(noOverlap);

    // 特殊业务只能由特殊窗口办理
    bool specialOnly = true;
    for (const Customer& cu : r.customers) {
        if (cu.type == ServiceType::Special && cu.served()) {
            if (cu.windowId < 1 || cu.windowId > c.specialWindowCount) specialOnly = false;
        }
    }
    CHECK(specialOnly);

    // 停止取号后不再有新客户到达
    bool withinHours = true;
    for (const Customer& cu : r.customers) {
        if (cu.arriveTime >= c.closeMinute) withinHours = false;
    }
    CHECK(withinHours);
}

void testLittleLaw() {
    g_case = "利特尔法则自校验 Lq = λ·Wq（链路积分与等候时长严格一致）";
    SimulationConfig c = cfgOf(3, 1);
    c.generalArrivalMean = 2.0;
    c.specialArrivalMean = 8.0;
    c.seed = 2026;

    RandomInput src;
    std::vector<InputRecord> records;
    std::vector<std::string> warns;
    std::string err;
    CHECK(src.prepare(c, records, warns, &err));
    SimulationResult r = runManual(c, records);
    SimulationReport rep = buildReport(r);

    double lambda = rep.totalServed / rep.observationMinutes;
    double predicted = lambda * rep.all.avgWait();
    CHECK(predicted > 0);
    CHECK_NEAR(rep.avgQueueAll, predicted, predicted * 1e-6);
}

void testDeterminism() {
    g_case = "同种子可复现";
    SimulationConfig c = cfgOf(3, 1);
    c.seed = 888;
    RandomInput src;
    std::vector<InputRecord> records;
    std::vector<std::string> warns;
    std::string err;
    src.prepare(c, records, warns, &err);

    SimulationResult r1 = runManual(c, records);
    SimulationResult r2 = runManual(c, records);
    CHECK(r1.customers.size() == r2.customers.size());
    bool same = true;
    for (std::size_t i = 0; i < r1.customers.size(); ++i) {
        if (std::fabs(r1.customers[i].endTime - r2.customers[i].endTime) > 1e-9) same = false;
    }
    CHECK(same);
}

void testHistoryQueryUpdate() {
    g_case = "查询与更新（History）";
    SimulationResult r = runManual(cfgOf(2, 1), {rec(540, ServiceType::Special, 3),
                                                 rec(540, ServiceType::General, 5),
                                                 rec(541, ServiceType::General, 5)});
    History h;
    h.setResult(r);
    CHECK(h.hasData());
    CHECK(h.findByTicket("G001") != nullptr);
    CHECK(h.findByTicket("X999") == nullptr);
    CHECK(h.findByType(ServiceType::General).size() == 2);
    CHECK(h.findByWindow(1).size() == 2); // 特殊窗口：S001 + 代办的 G002
    CHECK(h.findByWindow(2).size() == 1);

    std::vector<Customer*> top = h.topByDwell(2);
    CHECK(top.size() == 2);
    CHECK(top[0]->ticket == "G002"); // 逗留 7 分钟最长
    CHECK(top[1]->ticket == "G001");

    std::string msg;
    CHECK(h.correctDwell("G001", 8.0, &msg)); // 等候 0，服务 5 -> 改为逗留 8
    Customer* g1 = h.findByTicket("G001");
    CHECK(g1 != nullptr);
    CHECK_NEAR(g1->dwellTime(), 8.0, 1e-9);
    CHECK(!h.correctDwell("G002", 1.0, &msg)); // 小于其等候时间（2 分钟），应拒绝

    CHECK(h.relabelType("G001", ServiceType::Special, &msg));
    CHECK(h.findByTicket("G001")->type == ServiceType::Special);
    CHECK(h.findByType(ServiceType::Special).size() == 2);

    CHECK(h.removeRecord("G001", &msg));
    CHECK(h.findByTicket("G001") == nullptr);
    CHECK(h.result().customers.size() == 2);
    CHECK(!h.removeRecord("G001", &msg));

    // 删除后统计仍能被正确重算
    SimulationReport rep = buildReport(h.result());
    CHECK(rep.totalServed == 2);
    CHECK(rep.special.count == 1);
}

void testSerialWindow() {
    g_case = "串行排队：5 位客户单窗口依次办理";
    std::vector<InputRecord> recs;
    for (int i = 0; i < 5; ++i) recs.push_back(rec(540, ServiceType::General, 4));
    SimulationResult r = runManual(cfgOf(1, 0), recs);
    CHECK(r.customers.size() == 5);
    // 第 i 位应在 540 + 4i 开始，等候 4i 分钟
    for (std::size_t i = 0; i < r.customers.size(); ++i) {
        CHECK_NEAR(r.customers[i].startTime, 540 + 4.0 * static_cast<double>(i), 1e-9);
        CHECK_NEAR(r.customers[i].waitTime(), 4.0 * static_cast<double>(i), 1e-9);
    }
    CHECK_NEAR(r.customers.back().dwellTime(), 20, 1e-9);
}

} // namespace

int main() {
    std::cout << "===== bank-sim 单元测试 =====\n";
    testSortedList();
    testLinkedQueue();
    testClockAndConfig();
    testFileInput();
    testBasicSingleCustomer();
    testSpecialWindowBorrowing();
    testSpecialPriority();
    testStatistics();
    testSerialWindow();
    testInvariants();
    testLittleLaw();
    testDeterminism();
    testHistoryQueryUpdate();

    std::cout << "--------------------------------\n";
    std::cout << "通过 " << g_pass << " 项，失败 " << g_fail << " 项\n";
    if (g_fail == 0) {
        std::cout << "全部测试通过 ✔\n";
        return 0;
    }
    std::cout << "存在失败用例 ✘\n";
    return 1;
}
