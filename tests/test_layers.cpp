// 分层与数据结构自检：不依赖 MySQL，验证课设核心容器与统计口径
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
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
#include "dao/ConfigDao.h"
#include "dao/InputRecordDao.h"
#include "service/ConfigService.h"
#include "service/FileInputStrategy.h"
#include "service/RandomInputStrategy.h"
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

    // 10) 甲：SortedList truncate 的边界情况（n 比长度大、n = 0）
    common::SortedList<int> trimList;
    for (int v = 1; v <= 4; ++v) trimList.insert(v);
    trimList.truncate(10);
    assert(trimList.size() == 4 && trimList.front() == 1);
    trimList.truncate(0);
    assert(trimList.empty() && trimList.size() == 0);
    std::cout << "[OK] SortedList truncate 边界：n>=size 不动，n=0 清空\n";

    // 11) 甲：配置存盘再读回；文件不存在时整份用默认值
    service::ConfigService configService;
    entity::SimulationConfig savedCfg;
    savedCfg.windowCount = 6;
    savedCfg.specialWindowCount = 2;
    savedCfg.openMinute = 30;
    savedCfg.closeMinute = 510;
    savedCfg.limits.generalMin = 2;
    savedCfg.limits.generalMax = 4;
    savedCfg.limits.specialMin = 3;
    savedCfg.limits.specialMax = 12;
    savedCfg.generalArrivalMean = 3.5;
    savedCfg.specialArrivalMean = 10.0;
    savedCfg.seed = 12345;
    savedCfg.serveUntilEmpty = false;
    assert(configService.validate(savedCfg, nullptr));
    assert(configService.save("jia_config_tmp.txt", savedCfg));

    entity::SimulationConfig loadedCfg = configService.load("jia_config_tmp.txt");
    assert(loadedCfg.windowCount == 6 && loadedCfg.specialWindowCount == 2);
    assert(loadedCfg.openMinute == 30 && loadedCfg.closeMinute == 510);
    assert(loadedCfg.limits.generalMin == 2 && loadedCfg.limits.generalMax == 4);
    assert(loadedCfg.limits.specialMin == 3 && loadedCfg.limits.specialMax == 12);
    assert(loadedCfg.seed == 12345 && !loadedCfg.serveUntilEmpty);
    assert(loadedCfg.generalArrivalMean > 3.4 && loadedCfg.generalArrivalMean < 3.6);
    std::remove("jia_config_tmp.txt");

    entity::SimulationConfig missingCfg = configService.load("jia_no_such_config.txt");
    assert(missingCfg.windowCount == entity::SimulationConfig{}.windowCount);
    std::cout << "[OK] ConfigService：存盘 / 读取 / 缺省值\n";

    // 12) 甲：文件输入跳过坏行、超限时长按上限截断、缺时长给估计值
    {
        std::ofstream csv("jia_input_tmp.csv");
        csv << "\xEF\xBB\xBF# 这行故意带 UTF-8 BOM 的注释\n"
            << "arrive_time,type,duration\n"
            << "40,general,3\n"
            << "bad,general,3\n"
            << "50,special,99\n"
            << "600,general,2\n"
            << "60,g\n";
        csv.close();

        service::FileInputStrategy fileInput("jia_input_tmp.csv");
        std::vector<entity::InputRecord> records = fileInput.prepare(savedCfg);
        assert(records.size() == 3);                    // 坏行、超出营业时间的行被跳过
        assert(records[0].arriveTime == 40 && records[0].type == entity::ServiceType::General);
        assert(records[0].duration == 3 && records[0].hasDuration);
        assert(records[1].type == entity::ServiceType::Special);
        assert(records[1].duration == 12);              // 99 被截到 specialMax
        assert(!records[2].hasDuration && records[2].duration > 0);
        std::remove("jia_input_tmp.csv");
    }
    std::cout << "[OK] FileInputStrategy：坏行/超时间跳过，超限截断\n";

    // 13) 甲：随机输入同 seed 可复现、到达时间递增、时长在范围内
    {
        service::RandomInputStrategy randomInput;
        std::vector<entity::InputRecord> first = randomInput.prepareWithCount(savedCfg, 30);
        std::vector<entity::InputRecord> second = randomInput.prepareWithCount(savedCfg, 30);
        assert(!first.empty() && first.size() == second.size());
        for (std::size_t i = 0; i < first.size(); ++i) {
            assert(first[i].arriveTime == second[i].arriveTime);
            assert(first[i].duration == second[i].duration);
            if (i > 0) assert(first[i].arriveTime > first[i - 1].arriveTime);
            int low = savedCfg.limits.minFor(first[i].type);
            int high = savedCfg.limits.maxFor(first[i].type);
            assert(first[i].duration >= low && first[i].duration <= high);
        }
    }
    std::cout << "[OK] RandomInputStrategy：同 seed 可复现 + 时间递增 + 时长受限\n";

    // 14) 甲：Dao 行映射（驼峰字段 ↔ 下划线列名）
    {
        dao::Row row = dao::ConfigDao::toRow(savedCfg);
        entity::SimulationConfig back = dao::ConfigDao::fromRow(row);
        assert(back.windowCount == 6 && back.limits.specialMax == 12 && !back.serveUntilEmpty);

        entity::InputRecord record;
        record.id = 7;
        record.runId = 3;
        record.arriveTime = 45;
        record.type = entity::ServiceType::Special;
        record.duration = 9;
        record.hasDuration = true;
        dao::Row recordRow = dao::InputRecordDao::toRow(record);
        entity::InputRecord recordBack = dao::InputRecordDao::fromRow(recordRow);
        assert(recordBack.id == 7 && recordBack.runId == 3);
        assert(recordBack.arriveTime == 45 && recordBack.type == entity::ServiceType::Special);
        assert(recordBack.duration == 9 && recordBack.hasDuration);
    }
    std::cout << "[OK] ConfigDao / InputRecordDao 行映射\n";

    std::cout << "\n全部自检通过：common / entity / dao / service 分层与甲/乙/丙核心功能正常。\n";
    return 0;
}
