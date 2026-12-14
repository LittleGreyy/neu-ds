#pragma once
// =============================================================================
// common/Random.h
// 可复现的随机数发生器（给仿真用的）
// -----------------------------------------------------------------------------
// 【为什么不用 rand()】
//   1) rand() 每次运行结果一样，但质量差、周期短，做仿真容易出规律；
//   2) 本项目要求「同一个 seed 必须得到完全相同的一天」，
//      这样改参数做对比实验时，来的客户是同一批人，才叫控制变量。
//   所以自己写一个小而稳的算法：xorshift64*。
//
// 【三个方法各干什么】
//   uniform(a, b)       → [a, b) 之间的均匀小数（抽「今天几点来」用）
//   exponential(mean)   → 指数分布（泊松到达的间隔时间就是指数分布）
//   uniformInt(a, b)    → [a, b] 之间的整数（抽办理时长用）
//
// 【大一版说明】
//   · 状态用 unsigned long long（64 位），种子用 unsigned int（32 位），
//     就是普通整数，没有用 std::random_device 之类的复杂东西。
//   · 所有方法都不是 const，因为每次调用都会改变内部状态 state_。
// =============================================================================

namespace neu {
namespace bank {
namespace common {

class Random {
public:
    // 构造函数：不传种子时用 20261209（固定值，保证每次运行结果一样）
    explicit Random(unsigned int seed = 20261209);

    double uniform(double a, double b);        // [a, b) 均匀分布
    double exponential(double mean);           // 负指数分布，均值 mean
    int uniformInt(int a, int b);              // [a, b] 整数（两端都能取到）

    void reseed(unsigned int seed);            // 重新设种子，序列从头开始
    unsigned int seed() const { return seed_; }

private:
    double next01();                           // 返回 [0, 1) 的小数（内核）

    unsigned long long state_;                 // 当前状态（每取一次就变）
    unsigned int seed_;                        // 当初传进来的种子
};

} // common
} // bank
} // neu