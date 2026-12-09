#include "common/Random.h"

#include <cmath>

namespace neu::bank::common {

Random::Random(std::uint32_t seed) : state_(seed ? seed : 1ULL), seed_(seed) {}

void Random::reseed(std::uint32_t seed) {
    seed_ = seed;
    state_ = seed ? seed : 1ULL;
}

double Random::next01() {
    // xorshift64*：无需外部依赖，序列可复现
    std::uint64_t x = state_;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    state_ = x;
    return static_cast<double>(x * 2685821657736338717ULL) / 18446744073709551616.0;
}

double Random::uniform(double a, double b) { return a + (b - a) * next01(); }
double Random::exponential(double mean) { return -mean * std::log(1.0 - next01()); }
int Random::uniformInt(int a, int b) {
    if (b <= a) return a;
    return a + static_cast<int>(next01() * (b - a + 1));
}

} // namespace neu::bank::common
