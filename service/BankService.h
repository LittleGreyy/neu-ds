#pragma once
// =============================================================================
// service/BankService.h —— 仿真核心：把一批来客跑成一天的业务流水
// -----------------------------------------------------------------------------
// 【它做什么】
//   拿到「配置 + 来客名单」，从开门那一分钟开始，一分钟一分钟往后推：
//     ① 这一分钟有人到 → 按类型排进两个队列（普通队列 / 特殊队列）
//     ② 有窗口办完了 → 记离开事件、窗口空出来
//     ③ 派号：特殊窗口叫特殊客户，普通窗口叫普通客户，
//              还空着的特殊窗口可以「跨界」叫普通客户
//     ④ 记下这一分钟两个队列各有多少人（用来算平均队长）
//     ⑤ 到了关门时间、并且人都办完了 → 结束
//
// 【为什么用「逐分钟推进」而不是「事件驱动」】
//   事件驱动要维护一个按时间排序的事件表，还要算「下一件事发生在几点」，
//   逻辑绕，容易写错。银行一天才 480 分钟，逐分钟循环最多转 480 次，
//   慢不了多少，但每一步在干什么一眼就能看懂 —— 课设更看重讲得清。
//
// 【三个队列容器都是手写的】
//   LinkedQueue 是链式队列（叫号），SortedList 是有序链表（事件表按时间排）。
//   课程要求不许直接用 std::queue / std::sort，所以这些都得自己写。
// =============================================================================

#include <vector>

#include "common/LinkedQueue.h"
#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"
#include "entity/SimulationResult.h"
#include "entity/Window.h"

namespace neu {
namespace bank {
namespace service {

class BankService {
public:
    explicit BankService(entity::SimulationConfig cfg);

    // 装入来客名单（可以是随机生成的，也可以是从文件读的）
    void loadRecords(std::vector<entity::InputRecord> records);

    // 跑完整个营业日，返回结果
    entity::SimulationResult run();

    const entity::SimulationConfig& config() const { return cfg_; }
    const std::vector<entity::InputRecord>& records() const { return records_; }

private:
    // 把输入记录整理成客户（按到达时间排序、补票号、定办理时长）
    void buildCustomers();

    // 把「到达」事件按时间顺序写进事件日志
    void scheduleArrivals();

    // 把这一分钟到点的窗口释放掉
    void releaseFinished(int now);

    // 派号：三条规则
    void dispatch(int now);

    // 某个窗口开始服务某个客户
    void startService(int windowIndex, int customerIndex, int now);

    // 记录这一分钟的队长采样
    void recordQueueSample(int now, int generalSize, int specialSize);

    // 累加队列面积（人数 × 分钟）
    void integrateQueues(int now, int generalSize, int specialSize);

    bool allIdle() const;

    entity::SimulationConfig cfg_;
    std::vector<entity::InputRecord> records_;
    entity::SimulationResult result_;

    std::vector<entity::Customer> customers_;   // 下标就是客户编号
    std::vector<entity::Window> windows_;

    common::LinkedQueue<int> generalQ_;         // 普通队列，存 customers_ 的下标
    common::LinkedQueue<int> specialQ_;         // 特殊队列
    int nextArrival_;                           // 下一个还没入队的客户下标
    int seq_;                                   // 事件序号（同一分钟内排先后）
};

} // service
} // bank
} // neu