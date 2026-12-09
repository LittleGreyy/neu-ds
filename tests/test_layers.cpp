// 分层与数据结构自检：不依赖 MySQL，验证课设核心容器与统计口径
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
#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"
#include "entity/TypeStat.h"
#include "service/StatisticsService.h"

using namespace neu::bank;

int main() {
    // 1) 甲：SortedList 升序 + 稳定插入
    common::SortedList<int> sl;
    for (int v : {5, 3, 9, 3, 1, 7}) sl.insert(v);
    std::vector<int> got;
    sl.forEach([&](int v) { got.push_back(v); });
    assert((got == std::vector<int>{1, 3, 3, 5, 7, 9}));
    assert(sl.size() == 6 && sl.front() == 1);
    sl.truncate(3);
    assert(sl.size() == 3);
    std::cout << "[OK] SortedList 有序链表：升序 + 稳定 + truncate\n";

    // 2) 乙：LinkedQueue FIFO + removeIf
    common::LinkedQueue<int> q;
    for (int v : {1, 2, 3, 4, 5}) q.push(v);
    assert(q.front() == 1 && q.pop() == 1 && q.pop() == 2);
    assert(q.removeIf([](int v) { return v % 2 == 0; }) == 1);  // 移除 4
    assert(q.size() == 2 && q.pop() == 3 && q.pop() == 5 && q.empty());
    std::cout << "[OK] LinkedQueue 链式队列：FIFO + removeIf\n";

    // 3) 乙：Random 可复现 + 范围
    common::Random r1(20261209), r2(20261209);
    for (int i = 0; i < 100; ++i) {
        double a = r1.uniform(0.0, 10.0), b = r2.uniform(0.0, 10.0);
        assert(std::fabs(a - b) < 1e-12 && a >= 0.0 && a < 10.0);
    }
    std::cout << "[OK] Random 双随机流：可复现 + 范围\n";

    // 4) 甲：Clock
    assert(common::Clock::parse("10:05") == 605);
    assert(common::Clock::formatHM(605) == "10:05");
    std::cout << "[OK] Clock 时间格式化\n";

    // 5) 实体层纯值方法：逗留 ≠ 等待
    entity::Customer c;
    c.arriveTime = 10; c.startTime = 14; c.endTime = 19;
    c.state = entity::CustomerState::Done;
    assert(c.waitTime() == 4 && c.dwellTime() == 9);
    std::cout << "[OK] Customer：waitTime=4 / dwellTime=9（口径分离）\n";

    // 6) 丙：TypeStat 分类统计
    entity::TypeStat st;
    st.add(c);
    assert(st.count == 1 && st.avgDwell() == 9.0 && st.avgWait() == 4.0);
    std::cout << "[OK] TypeStat 平均逗留 / 平均等待\n";

    // 7) EventLess 稳定排序
    entity::Event e1, e2;
    e1.time = 5; e1.seq = 1; e2.time = 5; e2.seq = 2;
    entity::EventLess less;
    assert(less(e1, e2) && !less(e2, e1));
    std::cout << "[OK] EventLess 同刻按序号稳定\n";

    // 8) 配置校验
    entity::SimulationConfig cfg;
    assert(cfg.validate());
    cfg.windowCount = 0;
    assert(!cfg.validate());
    std::cout << "[OK] SimulationConfig::validate\n";

    // 9) 分层 include 方向可编译（编译通过即约束成立）
    service::StatisticsService stats;
    entity::SimulationResult result;
    entity::SimulationReport rep = stats.buildReport(result);
    assert(rep.totalArrived == 0);
    std::cout << "[OK] service → entity 依赖方向成立\n";

    std::cout << "\n全部自检通过：common / entity / service 三层结构与数据结构核心正常。\n";
    return 0;
}
