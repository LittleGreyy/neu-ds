#pragma once
// 乙 · S2 仿真与派号域 / common 横切
// 到达间隔与服务时长两条独立随机流（固定种子保证实验可复现）
#include <cstdint>

namespace neu::bank::common {

class Random {
public:
    explicit Random(std::uint32_t seed = 20261209);

    double uniform(double a, double b);        // [a,b) 均匀分布
    double exponential(double mean);           // 负指数分布（到达间隔）
    int    uniformInt(int a, int b);           // [a,b] 整数

    void reseed(std::uint32_t seed);
    std::uint32_t seed() const { return seed_; }

private:
    std::uint64_t state_;
    std::uint32_t seed_;
    double next01();                            // xorshift64* → [0,1)
};

} // namespace neu::bank::common
