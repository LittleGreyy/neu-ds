#include "common/Random.h"

#include <cmath>     // log

namespace neu {
namespace bank {
namespace common {

// -----------------------------------------------------------------------------
// 构造函数：记住种子，并把状态初始化成种子。
// 种子传 0 时状态强制为 1 —— xorshift 算法要求状态不能是 0，否则一直是 0。
// -----------------------------------------------------------------------------
Random::Random(unsigned int seed) {
    seed_ = seed;
    if (seed == 0) {
        state_ = 1ULL;
    } else {
        state_ = (unsigned long long)seed;
    }
}

void Random::reseed(unsigned int seed) {
    seed_ = seed;
    if (seed == 0) {
        state_ = 1ULL;
    } else {
        state_ = (unsigned long long)seed;
    }
}

// -----------------------------------------------------------------------------
// xorshift64* 算法：三步异或 + 移位，把它当成「打乱一个 64 位整数」。
//   >> 12  右移
//   << 25  左移（左移可能溢出，但无符号整数溢出是「自动取模」，属于正常行为）
//   >> 27  再右移
// 最后乘一个奇数常数，让高位也参与结果，再把 64 位整数缩到 [0,1)。
//
// 为什么除以 18446744073709551616.0：
//   unsigned long long 最大是 2^64 - 1，除以 2^64 正好落在 [0,1)。
// -----------------------------------------------------------------------------
double Random::next01() {
    unsigned long long x = state_;
    x = x ^ (x >> 12);
    x = x ^ (x << 25);
    x = x ^ (x >> 27);
    state_ = x;

    unsigned long long mixed = x * 2685821657736338717ULL;
    return (double)mixed / 18446744073709551616.0;
}

// [a, b) 上的均匀小数
double Random::uniform(double a, double b) {
    return a + (b - a) * next01();
}

// -----------------------------------------------------------------------------
// 指数分布：F(x) = 1 - e^(-x/mean) 的反函数。
// 令 u 是 [0,1) 的均匀数，则 x = -mean * ln(1 - u) 服从均值为 mean 的指数分布。
// 1 - u 不会等于 0（u 最大接近 1 但取不到 1），所以 log 不会出错。
// -----------------------------------------------------------------------------
double Random::exponential(double mean) {
    double u = next01();
    return -mean * std::log(1.0 - u);
}

// [a, b] 上的整数：先取 [0, b-a+1) 的整数，再加上 a
int Random::uniformInt(int a, int b) {
    if (b <= a) return a;
    int span = b - a + 1;
    int k = (int)(next01() * span);
    if (k >= span) k = span - 1;     // 防止浮点误差导致越界
    return a + k;
}

} // common
} // bank
} // neu