// Random.h —— 随机数发生器封装
//
// 用两个独立随机流：
//   arrivalStream_ ：生成客户到达间隔（泊松过程 -> 指数分布间隔）
//   serviceStream_ ：生成办理时长（均匀分布）
// 分开的好处是“只改窗口数或只改时长参数”时，到达序列保持不变，
// 便于做单变量敏感性分析（对照实验）。
#pragma once

#include <cmath>
#include <random>

namespace bank {

class Random {
public:
    explicit Random(unsigned seed) : arrival_(seed), service_(seed + 977) {}

    // [a, b] 均匀分布
    double uniform(double a, double b) {
        std::uniform_real_distribution<double> dist(a, b);
        return dist(service_);
    }

    // 均值 mean 的指数分布间隔（泊松到达过程）
    double exponential(double mean) {
        if (mean <= 0.0) return 0.0;
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        double u = dist(arrival_);
        if (u <= 1e-12) u = 1e-12;
        return -mean * std::log(u);
    }

private:
    std::mt19937 arrival_;
    std::mt19937 service_;
};

} // namespace bank
