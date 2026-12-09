#include "bank/Bank.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace bank {
namespace {

std::string pad3(int v) {
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%03d", v);
    return std::string(buf);
}

std::string fmt1(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", v);
    return std::string(buf);
}

} // namespace

Bank::Bank(const SimulationConfig& cfg) : cfg_(cfg), rng_(cfg.seed) {}

void Bank::loadRecords(std::vector<InputRecord> records, const std::string& description,
                       const std::string& sourceFile) {
    records_ = std::move(records);
    description_ = description;
    sourceFile_ = sourceFile;
}

void Bank::log(const std::string& line) {
    if (log_.size() < kMaxLogLines) log_.push_back(line);
}

// ---------------------------------------------------------------------------
// 装载客户并为每人预埋一个“到达事件”
// ---------------------------------------------------------------------------
void Bank::scheduleArrivals() {
    // 窗口按编号顺序创建：1..specialWindowCount 为特殊窗口，其余为普通窗口
    windows_.clear();
    for (int i = 1; i <= cfg_.windowCount; ++i) {
        windows_.push_back(Window(i, i <= cfg_.specialWindowCount));
    }

    byId_.assign(records_.size() + 1, nullptr);
    for (std::size_t i = 0; i < records_.size(); ++i) {
        const InputRecord& r = records_[i];
        Customer c;
        c.id = ++nextId_;
        c.type = r.type;
        c.arriveTime = r.arriveTime;
        c.plannedDuration = r.hasDuration ? r.duration : 0.0;
        c.state = CustomerState::Waiting;
        c.ticket = std::string(typeCode(r.type)) +
                   pad3(r.type == ServiceType::Special ? ++specialIssued_ : ++generalIssued_);

        customers_.push_back(c);
        byId_[c.id] = &customers_.back();

        Event e;
        e.time = r.arriveTime;
        e.seq = seq_++;
        e.kind = EventKind::Arrival;
        e.customerId = c.id;
        e.type = r.type;
        eventList_.insert(e, EventLess());
    }
}

// ---------------------------------------------------------------------------
// 队列长度的时间积分：area += 队长 × 经过时长
// ---------------------------------------------------------------------------
void Bank::integrateQueues(double until) {
    double dt = until - lastIntegrate_;
    if (dt <= 0) return;
    generalQueueArea_ += static_cast<double>(generalQueue_.size()) * dt;
    specialQueueArea_ += static_cast<double>(specialQueue_.size()) * dt;
    lastIntegrate_ = until;
}

void Bank::recordQueueSample() {
    if (timeline_.size() >= 200000) return;
    QueueSample s;
    s.time = currentTime_;
    s.generalSize = static_cast<int>(generalQueue_.size());
    s.specialSize = static_cast<int>(specialQueue_.size());
    timeline_.push_back(s);
}

// ---------------------------------------------------------------------------
// 客户到达：入队 + 尝试派号
// ---------------------------------------------------------------------------
void Bank::handleArrival(const Event& e) {
    Customer* c = byId_[e.customerId];
    if (c == nullptr) return;
    c->state = CustomerState::Waiting;

    if (c->type == ServiceType::Special) {
        specialQueue_.push(c);
        peakSpecial_ = std::max(peakSpecial_, static_cast<int>(specialQueue_.size()));
    } else {
        generalQueue_.push(c);
        peakGeneral_ = std::max(peakGeneral_, static_cast<int>(generalQueue_.size()));
    }
    recordQueueSample();

    if (log_.size() < kMaxLogLines) {
        log("[" + Clock::format(currentTime_) + "] 到达 " + c->ticket + "（" +
            typeFullName(c->type) + "），一般队列 " +
            std::to_string(generalQueue_.size()) + " 人，特殊队列 " +
            std::to_string(specialQueue_.size()) + " 人");
    }

    dispatch();
}

// ---------------------------------------------------------------------------
// 客户离开：释放窗口 + 立即补位
// ---------------------------------------------------------------------------
void Bank::handleDeparture(const Event& e) {
    Customer* c = byId_[e.customerId];
    if (c == nullptr) return;

    c->endTime = e.time;
    c->state = CustomerState::Finished;

    if (c->windowId >= 1 && c->windowId <= static_cast<int>(windows_.size())) {
        windows_[c->windowId - 1].release();
    }

    if (log_.size() < kMaxLogLines) {
        log("[" + Clock::format(currentTime_) + "] 离开 " + c->ticket + " 窗口" +
            std::to_string(c->windowId) + "，等候 " + fmt1(c->waitTime()) + " 分钟，逗留 " +
            fmt1(c->dwellTime()) + " 分钟");
    }

    dispatch();
}

// ---------------------------------------------------------------------------
// 派号规则（需求 (4) 的关键实现）
//   R1 特殊号优先进入空闲的特殊窗口；
//   R2 一般号进入空闲的普通窗口；
//   R3 若特殊窗口仍然空闲，允许其办理一般业务（跨界支援）；
//   R4 三类分配循环执行，直到没有可分配的（窗口, 客户）组合为止。
// 说明：R1 必须排在 R3 之前，否则特殊窗口会被一般号占满，特殊客户被饿死。
// ---------------------------------------------------------------------------
void Bank::dispatch() {
    bool changed = true;
    while (changed) {
        changed = false;

        // R1：特殊号 -> 空闲特殊窗口
        for (Window& w : windows_) {
            if (!w.specialCapable() || !w.idle()) continue;
            if (specialQueue_.empty()) break;
            Customer* c = specialQueue_.pop();
            assignTo(w, c);
            changed = true;
        }

        // R2：一般号 -> 空闲普通窗口
        for (Window& w : windows_) {
            if (w.specialCapable() || !w.idle()) continue;
            if (generalQueue_.empty()) break;
            Customer* c = generalQueue_.pop();
            assignTo(w, c);
            changed = true;
        }

        // R3：一般号 -> 空闲特殊窗口（先把特殊号清空，才轮到一般号）
        for (Window& w : windows_) {
            if (!w.specialCapable() || !w.idle()) continue;
            if (generalQueue_.empty()) break;
            Customer* c = generalQueue_.pop();
            assignTo(w, c);
            changed = true;
        }

        if (changed) recordQueueSample();
    }
}

// ---------------------------------------------------------------------------
double Bank::drawDuration(ServiceType type) {
    double lo = cfg_.limits.minFor(type);
    double hi = cfg_.limits.maxFor(type);
    if (hi < lo) hi = lo;
    double v = rng_.uniform(lo, hi);
    return std::round(v * 10.0) / 10.0; // 精确到 0.1 分钟
}

void Bank::assignTo(Window& w, Customer* c) {
    double dur = c->plannedDuration > 0 ? c->plannedDuration : drawDuration(c->type);
    double start = currentTime_;

    c->startTime = start;
    c->endTime = start + dur;
    c->plannedDuration = dur;
    c->windowId = w.id();
    c->state = CustomerState::Serving;

    w.assign(c, start, dur);

    Event d;
    d.time = c->endTime;
    d.seq = seq_++;
    d.kind = EventKind::Departure;
    d.customerId = c->id;
    eventList_.insert(d, EventLess());

    if (log_.size() < kMaxLogLines) {
        std::string tag = w.specialCapable() ? (c->type == ServiceType::Special ? "特殊" : "特殊窗口代一般")
                                             : "普通";
        log("[" + Clock::format(start) + "] 叫号 " + std::to_string(w.id()) + "号窗口(" + tag +
            ") <- " + c->ticket + "，业务 " + typeFullName(c->type) + "，预计 " + fmt1(dur) +
            " 分钟，已等候 " + fmt1(c->waitTime()) + " 分钟");
    }
}

// ---------------------------------------------------------------------------
// 主循环
// ---------------------------------------------------------------------------
SimulationResult Bank::run() {
    // 重置状态，保证同一对象可重复运行（例如改参数后重跑）
    customers_.clear();
    byId_.clear();
    windows_.clear();
    eventList_.clear();
    generalQueue_.clear();
    specialQueue_.clear();
    timeline_.clear();
    log_.clear();
    generalQueueArea_ = specialQueueArea_ = 0.0;
    peakGeneral_ = peakSpecial_ = 0;
    seq_ = 0;
    nextId_ = 0;
    generalIssued_ = specialIssued_ = 0;
    currentTime_ = cfg_.openMinute;
    lastIntegrate_ = cfg_.openMinute;
    rng_ = Random(cfg_.seed);

    scheduleArrivals();
    recordQueueSample();

    while (!eventList_.empty()) {
        Event e = eventList_.popFront();

        // 若配置为“到点即停止服务”，则把尚未办结的客户留在场外
        if (!cfg_.serveUntilEmpty && e.time > cfg_.closeMinute) break;

        currentTime_ = e.time;
        integrateQueues(e.time);

        if (e.kind == EventKind::Arrival) {
            handleArrival(e);
        } else {
            handleDeparture(e);
        }
    }

    // 收尾：把观察区间的末尾积分补上
    double lastLeave = cfg_.openMinute;
    for (const Customer& c : customers_) {
        if (c.served() && c.endTime > lastLeave) lastLeave = c.endTime;
    }
    double endOfObservation = std::max(lastLeave, cfg_.closeMinute);
    integrateQueues(endOfObservation);

    SimulationResult result;
    result.config = cfg_;
    result.inputDescription = description_;
    result.inputFile = sourceFile_;
    result.customers.assign(customers_.begin(), customers_.end());
    result.queueTimeline = timeline_;
    result.eventLog = log_;
    result.peakGeneral = peakGeneral_;
    result.peakSpecial = peakSpecial_;
    result.generalQueueArea = generalQueueArea_;
    result.specialQueueArea = specialQueueArea_;
    result.observationMinutes = endOfObservation - cfg_.openMinute;
    result.totalArrived = static_cast<int>(customers_.size());

    for (const Window& w : windows_) {
        WindowSnapshot s;
        s.id = w.id();
        s.specialCapable = w.specialCapable();
        s.servedGeneral = w.servedGeneral();
        s.servedSpecial = w.servedSpecial();
        s.borrowedForGeneral = w.borrowedForGeneral();
        s.busyMinutes = w.busyMinutes();
        result.windows.push_back(s);
    }

    return result;
}

} // namespace bank
