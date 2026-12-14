#pragma once
// =============================================================================
// entity/InputRecord.h —— 实体层 · 一条来客记录（对应表 input_record）
// -----------------------------------------------------------------------------
// 这是「输入」的最小编码：第几分钟来、办什么业务、办多久。
// 三种输入方式（随机生成 / 读 CSV / 手敲）最后都产出这个结构体，
// 仿真器只认它，不关心数据是从哪来的。
//
// hasDuration 的作用：
//   随机生成时我们直接给了办理时长，hasDuration = true；
//   如果某份输入只写了「第 3 分钟来一个一般客户」，没写办多久，
//   hasDuration = false，仿真器就会按指数分布自己抽一个。
// =============================================================================

#include <string>

#include "entity/Enums.h"

namespace neu {
namespace bank {
namespace entity {

struct InputRecord {
    int id = 0;                     // 序号（第几条记录）
    int runId = 0;                  // 归属的仿真批次号
    int arriveTime = 0;             // 第几分钟到达
    ServiceType type = ServiceType::General;
    int duration = 0;               // 办理时长（分钟）
    bool hasDuration = false;       // 上面那个时长是不是真的填了

    // -------------------------------------------------------------------------
    // 把一行文本里的业务类型翻译成枚举。
    // 认这几种写法：general / g / 0 / 1 / 2 / special / s / 特殊 / 一般
    //   · 首字母 s/S 或者数字 1、2 → 特殊
    //   · 中文「特殊」两个字的第一个字节是 0xE7，也判成特殊
    //     （GBK/UTF-8 编码下「特」的首字节都是 0xE7，这里只做粗略判断）
    // -------------------------------------------------------------------------
    static ServiceType parseServiceType(const std::string& text) {
        if (text.empty()) return ServiceType::General;

        char c = text[0];
        if (c == 's' || c == 'S') return ServiceType::Special;
        if (c == '1' || c == '2') return ServiceType::Special;
        if ((unsigned char)c == 0xE7) return ServiceType::Special;
        return ServiceType::General;
    }

    // -------------------------------------------------------------------------
    // 事件表按到达时间排序要用到它（SortedList 要求元素能写 a < b）。
    // 只比较到达时刻，因为本类排序的唯一用途就是「把客户按来的先后排好」。
    // -------------------------------------------------------------------------
    bool operator<(const InputRecord& other) const {
        return arriveTime < other.arriveTime;
    }
};

} // entity
} // bank
} // neu