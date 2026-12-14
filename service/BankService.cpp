#include "service/BankService.h"

#include <cstddef>

#include "common/Random.h"
#include "common/SortedList.h"
#include "service/SimTuning.h"

namespace neu {
namespace bank {
namespace service {

// -----------------------------------------------------------------------------
// 按指数分布抽一个办理时长，再夹进上下限。
//   + 0.5 再取整 = 四舍五入（直接 (int) 是截断，会把 3.9 变成 3）
// -----------------------------------------------------------------------------
static int pickDuration(common::Random& rng, entity::ServiceType type,
                        const entity::ServiceLimits& limits) {
    double mean;
    if (type == entity::ServiceType::Special) {
        mean = tuning::kSpecialDurationMean;
    } else {
        mean = tuning::kGeneralDurationMean;
    }

    double raw = rng.exponential(mean);
    int v = (int)(raw + 0.5);

    int lo = limits.minFor(type);
    int hi = limits.maxFor(type);
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    return v;
}

// 把已经写好的时长夹进合法范围（文件/手工输入可能写了 20 分钟）
static int clampDuration(int v, entity::ServiceType type,
                         const entity::ServiceLimits& limits) {
    int lo = limits.minFor(type);
    int hi = limits.maxFor(type);
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    return v;
}

BankService::BankService(entity::SimulationConfig cfg) {
    cfg_ = cfg;
    nextArrival_ = 0;
    seq_ = 0;
}

void BankService::loadRecords(std::vector<entity::InputRecord> records) {
    records_ = records;
}

// =============================================================================
// 主流程
// =============================================================================
entity::SimulationResult BankService::run() {
    // ---- 0. 清空上一次跑的结果（同一个对象可以重复 run） ----
    result_ = entity::SimulationResult();
    customers_.clear();
    windows_.clear();
    generalQ_.clear();
    specialQ_.clear();
    nextArrival_ = 0;
    seq_ = 0;

    // ---- 1. 准备客户 ----
    buildCustomers();

    // ---- 2. 开窗口：前 specialWindowCount 个是特殊窗口 ----
    for (int i = 0; i < cfg_.windowCount; i++) {
        entity::Window w;
        w.id = i + 1;
        w.runId = 0;
        if (i < cfg_.specialWindowCount) {
            w.type = entity::WindowType::Special;
            w.specialCapable = true;
        } else {
            w.type = entity::WindowType::General;
            w.specialCapable = false;
        }
        windows_.push_back(w);
    }

    // ---- 3. 记录到达事件 ----
    scheduleArrivals();
    result_.totalArrived = (int)customers_.size();

    // ---- 4. 逐分钟循环 ----
    int now = cfg_.openMinute;

    // 最后一个要处理的分钟：
    //   不再服务新客户 → 关门前一分钟
    //   要服务到底     → 关门后再给 480 分钟余量
    int lastMinute = cfg_.closeMinute - 1;
    if (cfg_.serveUntilEmpty) {
        lastMinute = cfg_.closeMinute + tuning::kServeUntilEmptyBonusMinutes;
    }

    int lastSimulated = cfg_.openMinute;

    while (true) {
        // ① 这一分钟到达的客户入队
        while (nextArrival_ < (int)customers_.size()
               && customers_[nextArrival_].arriveTime <= now) {
            if (customers_[nextArrival_].type == entity::ServiceType::Special) {
                specialQ_.push(nextArrival_);
            } else {
                generalQ_.push(nextArrival_);
            }
            nextArrival_ = nextArrival_ + 1;
        }

        // ② 办完的窗口释放
        releaseFinished(now);

        // ③④⑤ 派号（三条规则在 dispatch 里）
        dispatch(now);

        // ⑥ 采样与面积
        int g = generalQ_.size();
        int s = specialQ_.size();
        recordQueueSample(now, g, s);
        integrateQueues(now, g, s);

        lastSimulated = now;

        // ⑦ 结束判断
        if (now >= lastMinute) break;

        if (cfg_.serveUntilEmpty && now >= cfg_.closeMinute) {
            bool noMoreArrivals = (nextArrival_ >= (int)customers_.size());
            if (noMoreArrivals && generalQ_.empty() && specialQ_.empty() && allIdle()) {
                break;      // 人都走光了，提前收工
            }
        }

        now = now + tuning::kStepMinutes;
    }

    // ---- 5. 汇总 ----
    result_.observationMinutes = lastSimulated - cfg_.openMinute + tuning::kStepMinutes;
    if (result_.observationMinutes <= 0) {
        result_.observationMinutes = 1;     // 至少算 1 分钟，避免后面除零
    }

    result_.customers = customers_;

    for (int i = 0; i < (int)windows_.size(); i++) {
        entity::WindowSnapshot snap;
        snap.specialCapable = windows_[i].specialCapable;
        snap.servedGeneral = windows_[i].servedGeneral;
        snap.servedSpecial = windows_[i].servedSpecial;
        snap.borrowedForGeneral = windows_[i].borrowedForGeneral;
        snap.busyMinutes = windows_[i].busyMinutes;
        result_.windows.push_back(snap);
    }

    return result_;
}

// =============================================================================
// 准备客户
//   用有序链表按到达时间排一遍，保证 customers_ 里的顺序就是「谁先来」。
//   这样主循环里 nextArrival_ 只需要一直往后走，不用每步找下一个人。
// =============================================================================
void BankService::buildCustomers() {
    common::SortedList<entity::InputRecord> ordered;
    for (int i = 0; i < (int)records_.size(); i++) {
        ordered.insert(records_[i]);
    }

    common::Random rng(cfg_.seed);
    int ticket = 0;

    const common::SortedList<entity::InputRecord>::Node* p = ordered.head();
    while (p != NULL) {
        const entity::InputRecord& rec = p->value;

        entity::Customer c;
        ticket = ticket + 1;
        c.id = ticket;
        c.ticket = ticket;
        c.runId = 0;
        c.type = rec.type;
        c.arriveTime = rec.arriveTime;

        if (rec.hasDuration && rec.duration > 0) {
            c.plannedDuration = clampDuration(rec.duration, rec.type, cfg_.limits);
        } else {
            // 没给时长，按指数分布抽一个
            c.plannedDuration = pickDuration(rng, rec.type, cfg_.limits);
        }

        customers_.push_back(c);
        p = p->next;
    }
}

// =============================================================================
// 到达事件：用有序链表排好再写进日志
// =============================================================================
void BankService::scheduleArrivals() {
    common::SortedList<entity::Event> table;

    for (int i = 0; i < (int)customers_.size(); i++) {
        entity::Event e;
        e.time = customers_[i].arriveTime;
        seq_ = seq_ + 1;
        e.seq = seq_;
        e.kind = entity::EventKind::Arrive;
        e.customerId = customers_[i].id;
        e.type = customers_[i].type;
        table.insert(e);
    }

    const common::SortedList<entity::Event>::Node* p = table.head();
    while (p != NULL) {
        result_.eventLog.push_back(p->value);
        p = p->next;
    }
}

// =============================================================================
// 释放到点的窗口
// =============================================================================
void BankService::releaseFinished(int now) {
    for (int i = 0; i < (int)windows_.size(); i++) {
        entity::Window& w = windows_[i];
        if (w.idle()) continue;

        int finishAt = w.startTime + w.plannedDuration;
        if (now < finishAt) continue;

        int used = now - w.startTime;
        if (used < 1) used = 1;     // 时长为 0 时至少算忙了 1 分钟

        entity::Customer& c = customers_[w.current];
        c.endTime = now;
        c.state = entity::CustomerState::Done;

        if (c.type == entity::ServiceType::Special) {
            w.servedSpecial = w.servedSpecial + 1;
        } else {
            w.servedGeneral = w.servedGeneral + 1;
        }

        // 离开事件
        entity::Event e;
        e.time = now;
        seq_ = seq_ + 1;
        e.seq = seq_;
        e.kind = entity::EventKind::Depart;
        e.customerId = c.id;
        e.type = c.type;
        result_.eventLog.push_back(e);

        w.release(used);
    }
}

// =============================================================================
// 派号：三条规则
//   R1 特殊窗口 → 特殊客户（特殊业务只有特殊窗口能办）
//   R2 普通窗口 → 普通客户
//   R3 还空着的特殊窗口 → 普通客户（跨界，不然特殊窗口会闲死）
// =============================================================================
void BankService::dispatch(int now) {
    // R1
    if (tuning::kEnableRule1Special) {
        for (int i = 0; i < (int)windows_.size(); i++) {
            if (windows_[i].specialCapable == false) continue;
            if (windows_[i].idle() == false) continue;
            if (specialQ_.empty()) break;

            int index = specialQ_.pop();
            startService(i, index, now);
        }
    }

    // R2
    if (tuning::kEnableRule2General) {
        for (int i = 0; i < (int)windows_.size(); i++) {
            if (windows_[i].specialCapable) continue;    // 这个循环只找普通窗口
            if (windows_[i].idle() == false) continue;
            if (generalQ_.empty()) break;

            int index = generalQ_.pop();
            startService(i, index, now);
        }
    }

    // R3
    if (tuning::kEnableRule3Cross) {
        for (int i = 0; i < (int)windows_.size(); i++) {
            if (windows_[i].specialCapable == false) continue;
            if (windows_[i].idle() == false) continue;
            if (generalQ_.empty()) break;

            int index = generalQ_.pop();
            startService(i, index, now);
            windows_[i].borrowedForGeneral = windows_[i].borrowedForGeneral + 1;
        }
    }
}

void BankService::startService(int windowIndex, int customerIndex, int now) {
    entity::Window& w = windows_[windowIndex];
    entity::Customer& c = customers_[customerIndex];

    c.state = entity::CustomerState::Serving;
    c.startTime = now;
    c.windowId = w.id;

    w.assign(customerIndex, now, c.plannedDuration);

    entity::Event e;
    e.time = now;
    seq_ = seq_ + 1;
    e.seq = seq_;
    e.kind = entity::EventKind::Dispatch;
    e.customerId = c.id;
    e.type = c.type;
    result_.eventLog.push_back(e);
}

// =============================================================================
// 队长的采样与面积
//   面积 = Σ(这一分钟排队人数 × 1 分钟)
//   平均队长 = 面积 / 总分钟数
// =============================================================================
void BankService::recordQueueSample(int now, int generalSize, int specialSize) {
    if ((int)result_.queueTimeline.size() >= tuning::kMaxQueueSamples) return;

    entity::QueueSample q;
    q.time = now;
    q.generalSize = generalSize;
    q.specialSize = specialSize;
    result_.queueTimeline.push_back(q);

    if (generalSize > result_.peakGeneral) result_.peakGeneral = generalSize;
    if (specialSize > result_.peakSpecial) result_.peakSpecial = specialSize;
}

void BankService::integrateQueues(int now, int generalSize, int specialSize) {
    // now 现在用不到（步长是固定的），留着是为了以后改成按 5 分钟采样
    (void)now;

    result_.generalQueueArea = result_.generalQueueArea
                             + (double)generalSize * tuning::kStepMinutes;
    result_.specialQueueArea = result_.specialQueueArea
                             + (double)specialSize * tuning::kStepMinutes;
}

bool BankService::allIdle() const {
    for (int i = 0; i < (int)windows_.size(); i++) {
        if (windows_[i].idle() == false) return false;
    }
    return true;
}

} // service
} // bank
} // neu