#pragma once
// =============================================================================
// service/SensitivityService.h —— 敏感性分析：窗口数对等待时间的影响
// -----------------------------------------------------------------------------
// 做法很直接：把窗口数从 min 改到 max，每种方案都用「同一批客户」跑一遍，
// 比较平均等待时间。客户一样、只有窗口数变，才叫控制变量。
//
// 【为什么每轮要重新生成客户】
//   这里的「同一批」是指同一个随机种子、同样的生成规则，
//   不是把一份名单复制五遍 —— 因为窗口数变了，营业时间内的服务能力变了，
//   用原来那份名单会出现「多开窗口反而等更久」的假象（有些人本来没来）。
//   用同一个 seed 生成，客户的到达时刻和类型完全一样，只有窗口数不同。
//
// 【落库顺序不能错】
//   先 saveReport() 拿自增 id → 填进 row.reportId → 再 insert 本行。
//   反了就会存下一堆 report_id = 0 的孤儿行。
// =============================================================================

#include <vector>

#include "entity/SensitivityRow.h"
#include "entity/SimulationConfig.h"

namespace neu {
namespace bank {

namespace dao {
class ReportDao;
class SensitivityRowDao;
}

namespace service {

class SensitivityService {
public:
    SensitivityService(dao::ReportDao& reports, dao::SensitivityRowDao& rows);

    // 每轮默认 200 个客户。
    // 太少（比如 20 个）曲线会剧烈抖动，看起来像「窗口多了反而更慢」；
    // 太多则每轮都慢，而曲线形状早就稳定了。
    static const int kDefaultSampleSize = 200;

    // 简化入口：分析批次号用 0，样本量用默认值
    std::vector<entity::SensitivityRow> runRange(int minWindows, int maxWindows,
                                                 entity::SimulationConfig base);

    // 正式入口
    //   analysisRunId：把这一批对比行归到同一次分析下（不是被仿真的 runId）
    //   sampleSize   ：每轮多少人，<= 0 时回落成默认值
    std::vector<entity::SensitivityRow> runRange(int minWindows, int maxWindows,
                                                 entity::SimulationConfig base,
                                                 int analysisRunId, int sampleSize);

private:
    dao::ReportDao& reportDao_;
    dao::SensitivityRowDao& rowDao_;
};

} // service
} // bank
} // neu