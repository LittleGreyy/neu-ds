#include "service/BankService.h"

#include <algorithm>
#include <queue>
#include "common/LinkedQueue.h"
#include "common/SortedList.h"
#include "entity/Customer.h"
#include "entity/Event.h"
#include "entity/QueueSample.h"
#include "entity/Window.h"

namespace neu::bank::service {

BankService::BankService(entity::SimulationConfig cfg)
    : cfg_(cfg), rng_(cfg.seed) {}

void BankService::loadRecords(std::vector<entity::InputRecord> records) {
    records_ = std::move(records);
}

void BankService::scheduleArrivals() {
    // 用 SortedList（甲的手写有序链表）按到达时间稳定排序
    struct Arr {
        entity::InputRecord rec;
    };
    struct Less {
        bool operator()(const Arr& a, const Arr& b) const {
            return a.rec.arriveTime < b.rec.arriveTime;
        }
    };
    common::SortedList<Arr, Less> timeline;
    for (const auto& r : records_) timeline.insert(Arr{r});

    int seq = 0;
    timeline.forEach([&](const Arr& a) {
        entity::Event e;
        e.id = ++seq; e.time = a.rec.arriveTime; e.seq = seq;
        e.kind = entity::EventKind::Arrive;
        e.customerId = a.rec.id; e.type = a.rec.type;
        result_.eventLog.push_back(e);
    });
}

void BankService::recordQueueSample(int now, int g, int s) {
    entity::QueueSample q;
    q.time = now; q.generalSize = g; q.specialSize = s;
    result_.queueTimeline.push_back(q);
    result_.peakGeneral = std::max(result_.peakGeneral, g);
    result_.peakSpecial = std::max(result_.peakSpecial, s);
}

void BankService::integrateQueues(int /*now*/, int g, int s) {
    result_.generalQueueArea += g;
    result_.specialQueueArea += s;
}

entity::SimulationResult BankService::run() {
    result_ = entity::SimulationResult{};
    result_.configId = cfg_.id;
    result_.inputDescription = "BankService 事件驱动仿真";
    result_.observationMinutes = cfg_.closeMinute - cfg_.openMinute;
    result_.totalArrived = static_cast<int>(records_.size());
    scheduleArrivals();

    // 窗口：前 specialWindowCount 个为特殊窗口
    std::vector<entity::Window> windows(static_cast<std::size_t>(cfg_.windowCount));
    for (std::size_t i = 0; i < windows.size(); ++i) {
        windows[i].id = static_cast<int>(i) + 1;
        windows[i].specialCapable = (static_cast<int>(i) < cfg_.specialWindowCount);
        windows[i].type = windows[i].specialCapable ? entity::WindowType::Special
                                                    : entity::WindowType::General;
    }

    // 两条叫号队列（乙的手写链式队列），存客户在 records_ 中的下标
    common::LinkedQueue<int> generalQ, specialQ;
    std::vector<entity::Customer> customers(records_.size());
    for (std::size_t i = 0; i < records_.size(); ++i) {
        customers[i].id = static_cast<int>(i) + 1;
        customers[i].ticket = static_cast<int>(i) + 1;
        customers[i].arriveTime = records_[i].arriveTime;
        customers[i].type = records_[i].type;
        customers[i].plannedDuration = records_[i].duration;
    }

    std::size_t nextArrival = 0;
    int lastMinute = cfg_.closeMinute;
    if (cfg_.serveUntilEmpty) lastMinute += 8 * 60;   // 停止取号后给足办完余量

    for (int now = cfg_.openMinute; now <= lastMinute; ++now) {
        // 1) 到达入队（同刻先办结后到达由派号顺序保证）
        while (nextArrival < customers.size()
               && customers[nextArrival].arriveTime <= now) {
            if (customers[nextArrival].type == entity::ServiceType::Special)
                specialQ.push(static_cast<int>(nextArrival));
            else
                generalQ.push(static_cast<int>(nextArrival));
            ++nextArrival;
        }
        // 2) 办结释放窗口
        for (auto& w : windows) {
            if (!w.idle() && w.startTime + w.plannedDuration <= now) {
                int idx = w.current;
                customers[idx].endTime = w.startTime + w.plannedDuration;
                customers[idx].state = entity::CustomerState::Done;
                if (customers[idx].type == entity::ServiceType::Special) ++w.servedSpecial;
                else ++w.servedGeneral;
                w.release(w.plannedDuration);
            }
        }
        // 3) 派号三规则：特殊号优先 → 空窗口优先 → 特殊窗口跨界回收
        for (auto& w : windows) {
            if (w.idle()) {
                int pick = -1;
                if (w.specialCapable && !specialQ.empty()) pick = specialQ.pop();
                else if (!generalQ.empty()) pick = generalQ.pop();
                else if (w.specialCapable && !specialQ.empty()) pick = specialQ.pop();
                if (pick < 0) continue;
                if (w.specialCapable && customers[pick].type == entity::ServiceType::General)
                    ++w.borrowedForGeneral;
                customers[pick].startTime = now;
                customers[pick].windowId = w.id;
                customers[pick].state = entity::CustomerState::Serving;
                w.assign(pick, now, customers[pick].plannedDuration);
            }
        }
        // 4) 队长采样与积分
        int g = static_cast<int>(generalQ.size()), s = static_cast<int>(specialQ.size());
        recordQueueSample(now, g, s);
        integrateQueues(now, g, s);

        bool allDone = nextArrival >= customers.size() && generalQ.empty() && specialQ.empty()
                    && std::all_of(windows.begin(), windows.end(),
                                   [](const entity::Window& w) { return w.idle(); });
        if (allDone) { result_.observationMinutes = now - cfg_.openMinute; break; }
    }

    result_.customers = customers;
    for (const auto& w : windows) {
        entity::WindowSnapshot s;
        s.id = w.id; s.specialCapable = w.specialCapable;
        s.servedGeneral = w.servedGeneral; s.servedSpecial = w.servedSpecial;
        s.borrowedForGeneral = w.borrowedForGeneral; s.busyMinutes = w.busyMinutes;
        result_.windows.push_back(s);
    }
    return result_;
}

} // namespace neu::bank::service
