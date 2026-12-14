// =============================================================================
// tests/test_layers.cpp —— 分层与数据结构自检（不需要数据库）
// -----------------------------------------------------------------------------
// 每个用例都是「手工造数据 → 调一次 → 断言结果」，
// 断言用 assert，失败时程序会直接停在那一行，能看出是哪个用例挂的。
// =============================================================================

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#include "common/Clock.h"
#include "common/LinkedQueue.h"
#include "common/Random.h"
#include "common/SortedList.h"
#include "entity/Customer.h"
#include "entity/Enums.h"
#include "entity/Event.h"
#include "entity/SimulationConfig.h"
#include "entity/TypeStat.h"
#include "service/StatisticsService.h"

using namespace neu::bank;

int main() {
    // ---------------------------------------------------------------------
    // 1) 有序链表：升序 + 相同元素保持插入顺序 + truncate
    // ---------------------------------------------------------------------
    common::SortedList<int> sorted;
    int values[6] = {5, 3, 9, 3, 1, 7};
    for (int i = 0; i < 6; i++) {
        sorted.insert(values[i]);
    }

    std::vector<int> got;
    common::SortedList<int>::Node* p = sorted.head();
    while (p != NULL) {
        got.push_back(p->value);
        p = p->next;
    }

    int expect[6] = {1, 3, 3, 5, 7, 9};
    assert((int)got.size() == 6);
    for (int i = 0; i < 6; i++) {
        assert(got[i] == expect[i]);
    }
    assert(sorted.size() == 6);
    assert(sorted.front() == 1);

    sorted.truncate(3);
    assert(sorted.size() == 3);
    std::cout << "[OK] SortedList：升序插入 + 稳定 + truncate\n";

    // ---------------------------------------------------------------------
    // 2) 链式队列：先进先出
    // ---------------------------------------------------------------------
    common::LinkedQueue<int> queue;
    for (int i = 1; i <= 5; i++) {
        queue.push(i);
    }
    assert(queue.front() == 1);
    assert(queue.pop() == 1);
    assert(queue.pop() == 2);
    assert(queue.size() == 3);
    assert(queue.pop() == 3);
    assert(queue.pop() == 4);
    assert(queue.pop() == 5);
    assert(queue.empty());
    std::cout << "[OK] LinkedQueue：FIFO\n";

    // ---------------------------------------------------------------------
    // 3) 随机数：同一个种子结果完全一样，且落在区间内
    // ---------------------------------------------------------------------
    common::Random r1(20261209);
    common::Random r2(20261209);
    for (int i = 0; i < 100; i++) {
        double a = r1.uniform(0.0, 10.0);
        double b = r2.uniform(0.0, 10.0);
        assert(std::fabs(a - b) < 1e-12);
        assert(a >= 0.0 && a < 10.0);
    }
    std::cout << "[OK] Random：可复现 + 范围正确\n";

    // ---------------------------------------------------------------------
    // 4) 时间格式化
    // ---------------------------------------------------------------------
    assert(common::Clock::parse("10:05") == 605);
    assert(common::Clock::formatHM(605) == "10:05");
    assert(common::Clock::parse("25:00") == -1);
    std::cout << "[OK] Clock：解析与格式化\n";

    // ---------------------------------------------------------------------
    // 5) 客户的两个时间口径：等待 ≠ 逗留
    // ---------------------------------------------------------------------
    entity::Customer c;
    c.arriveTime = 10;
    c.startTime = 14;
    c.endTime = 19;
    c.state = entity::CustomerState::Done;
    assert(c.waitTime() == 4);
    assert(c.dwellTime() == 9);

    // 没办完的客户，两个时间都返回 -1
    entity::Customer waiting;
    waiting.arriveTime = 10;
    assert(waiting.waitTime() == -1);
    assert(waiting.dwellTime() == -1);
    std::cout << "[OK] Customer：waitTime=4 / dwellTime=9\n";

    // ---------------------------------------------------------------------
    // 6) 统计累加器
    // ---------------------------------------------------------------------
    entity::TypeStat stat;
    stat.add(c);
    assert(stat.count == 1);
    assert(stat.avgWait() == 4.0);
    assert(stat.avgDwell() == 9.0);
    assert(stat.minDwell == 9);
    assert(stat.maxDwell == 9);
    assert(stat.sumDwellSq == 81);
    std::cout << "[OK] TypeStat：平均值 / 平方和 / 极值\n";

    // ---------------------------------------------------------------------
    // 7) 事件排序：同一时刻按 seq 稳定
    // ---------------------------------------------------------------------
    entity::Event e1;
    entity::Event e2;
    e1.time = 5;
    e1.seq = 1;
    e2.time = 5;
    e2.seq = 2;

    entity::EventLess less;
    assert(less(e1, e2) == true);
    assert(less(e2, e1) == false);
    std::cout << "[OK] EventLess：同刻按序号\n";

    // ---------------------------------------------------------------------
    // 8) 配置校验
    // ---------------------------------------------------------------------
    entity::SimulationConfig cfg;
    assert(cfg.validate() == true);

    cfg.windowCount = 0;
    assert(cfg.validate() == false);
    std::cout << "[OK] SimulationConfig：validate\n";

    // ---------------------------------------------------------------------
    // 9) 空结果的报表：不能除零、不能崩
    // ---------------------------------------------------------------------
    service::StatisticsService stats;
    entity::SimulationResult empty;
    entity::SimulationReport rep = stats.buildReport(empty);
    assert(rep.totalArrived == 0);
    assert(rep.totalServed == 0);
    assert(rep.all.count == 0);
    assert(rep.observationMinutes >= 1);
    std::cout << "[OK] StatisticsService：空结果不崩\n";

    std::cout << "\n全部自检通过。\n";
    return 0;
}