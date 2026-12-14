#pragma once
// =============================================================================
// entity/TypeStat.h —— 实体层 · 一类客户的统计累加器（对应表 type_stat）
// -----------------------------------------------------------------------------
// 【它是什么】
//   一个「边走边记」的小本子。每来一个客户就 add() 一次，
//   它只记几个总数：人数、等待总和、逗留总和、逗留平方和、最大最小值。
//   等全部客户都喂完了，再拿这些总数现算平均数、标准差。
//
// 【为什么不用 vector 把客户都存下来再算】
//   1) 只占几个整数，客户再多也不占额外内存；
//   2) 一次遍历就能算完平均数和标准差（有 Σx 和 Σx² 就够了：
//      方差 = E[X²] - E[X]²）。
//
// 【一个必须知道的坑】
//   minDwell 的初值必须是 0x7fffffff（int 的最大值），不能是 0。
//   如果写 0，任何正数都比它大，最小值永远停在 0，报表就会显示「最短逗留 0 分钟」。
//
// 【表里一次仿真三行】
//   category = "general" / "special" / "all"，三行分别是普通、特殊、总体。
// =============================================================================

#include <cmath>     // sqrt
#include <string>

#include "entity/Customer.h"

namespace neu {
namespace bank {
namespace entity {

struct TypeStat {
    int id = 0;                     // 数据库主键
    int runId = 0;                  // 归属的仿真批次
    std::string category = "all";   // 口径标签：general / special / all

    int count = 0;                  // 统计了多少个「已办结」客户

    long long sumWait = 0;          // 等待时间总和
    long long sumDwell = 0;         // 逗留时间总和
    long long sumDwellSq = 0;       // 逗留时间的平方和（算标准差用）

    int maxWait = 0;
    int maxDwell = 0;
    int minDwell = 0x7fffffff;      // 哨兵值：还没见过任何样本

    // -------------------------------------------------------------------------
    // 把一个客户并进来。
    //
    // 过滤规则：等待或逗留是负数就不算。
    //   因为没办完的客户 endTime 还是 -1，dwellTime() 会返回 -1，
    //   如果算进去，「平均逗留」会被拉低，还会出现「有人逗留 -1 分钟」。
    //   这条规则只在 add() 里判一次，别的地方不用再判。
    // -------------------------------------------------------------------------
    void add(const Customer& c) {
        int w = c.waitTime();
        int d = c.dwellTime();

        if (w < 0 || d < 0) return;      // 没办完的、数据异常的，不统计

        count = count + 1;
        sumWait = sumWait + w;
        sumDwell = sumDwell + d;

        // 1LL 把 int 提升成 long long 再相乘。
        // 如果直接写 d * d，两个 int 先按 int 乘，1000² 以上就可能溢出成负数，
        // 再赋给 long long 已经晚了 —— 这种错误编译器不会报警。
        sumDwellSq = sumDwellSq + 1LL * d * d;

        if (w > maxWait) maxWait = w;
        if (d > maxDwell) maxDwell = d;
        if (d < minDwell) minDwell = d;
    }

    // 平均等待（分钟）。count 为 0 时返回 0，避免除零。
    double avgWait() const {
        if (count == 0) return 0.0;
        return (double)sumWait / count;
    }

    // 平均逗留（分钟）= 等待 + 办理
    double avgDwell() const {
        if (count == 0) return 0.0;
        return (double)sumDwell / count;
    }

    // -------------------------------------------------------------------------
    // 逗留时间的「样本标准差」（分母是 n-1，不是 n）。
    //
    // 算法：先算方差 v = E[X²] - E[X]²，再乘 n/(n-1) 修正，最后开方。
    // 为什么是 n-1：这一天的客户是从「所有可能来的客户」里抽出来的一次样本，
    //   用 n-1 才是总体标准差的无偏估计。报告里要写清用的是样本标准差。
    //
    // count < 2 时算不出离散程度，返回 0。
    // -------------------------------------------------------------------------
    double sdDwell() const {
        if (count < 2) return 0.0;

        double m = avgDwell();
        double v = (double)sumDwellSq / count - m * m;

        // 理论上 v ≥ 0，但浮点相减可能得到 -0.0000001 这种极小负数，
        // 直接开方会变成 NaN，报表就坏了，所以先兜一下。
        if (v <= 0.0) return 0.0;

        return std::sqrt(v * count / (count - 1));
    }
};

} // entity
} // bank
} // neu