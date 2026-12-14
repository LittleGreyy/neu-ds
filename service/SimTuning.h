#pragma once
// =============================================================================
// service/SimTuning.h —— 仿真里的「魔法数字」集中放这里
// -----------------------------------------------------------------------------
// 为什么要单独一个文件：
//   仿真代码里到处是 3.0、8.0、480 这种数字，写死在函数里，过两天就没人知道
//   它是什么意思，改参数还得满工程搜索。
//   统一放到这里，改一个数就改一处，答辩时也能指着说「这是可调参数」。
//
// 【三个规则的开关】
//   R1 特殊客户 → 特殊窗口
//   R2 普通客户 → 普通窗口
//   R3 普通客户 → 空闲的特殊窗口（跨界办理）
//   把开关设成 false 就能单独关掉某条规则，用来做对比实验。
// =============================================================================

namespace neu {
namespace bank {
namespace tuning {

// 仿真步长：每 1 分钟推进一次
const int kStepMinutes = 1;

// 队列采样最多存多少条，防止极端参数下把内存撑爆
const int kMaxQueueSamples = 10000;

// 停止取号后，最多再等多少分钟让剩下的人办完（8 小时）
const int kServeUntilEmptyBonusMinutes = 480;

// 没给办理时长时，按指数分布抽：一般业务平均 3 分钟，特殊业务平均 8 分钟
const double kGeneralDurationMean = 3.0;
const double kSpecialDurationMean = 8.0;

// 每条规则是否启用
const bool kEnableRule1Special = true;
const bool kEnableRule2General = true;
const bool kEnableRule3Cross = true;

} // tuning
} // bank
} // neu