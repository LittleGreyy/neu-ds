#pragma once
// =============================================================================
// service/InputSourceService.h —— 来客数据的输入接口（抽象类）
// -----------------------------------------------------------------------------
// 三种输入方式都实现这个接口：
//   RandomInputStrategy  随机生成
//   FileInputStrategy    从 CSV 文件读
//   ManualInputStrategy  键盘手敲
//
// 【为什么用抽象类】
//   仿真器只关心「给我一批 InputRecord」，不关心数据是怎么来的。
//   以后要加「从数据库读」「从 Excel 读」，只要再写一个子类，
//   仿真器一行都不用改。这叫「面向接口编程」。
//
// 【纯虚函数 = 0】
//   写成 = 0 表示「我这一层不实现，子类必须实现」，这个类也就不能 new 了。
// =============================================================================

#include <string>
#include <vector>

#include "entity/InputRecord.h"
#include "entity/SimulationConfig.h"

namespace neu {
namespace bank {
namespace service {

class InputSourceService {
public:
    // 虚析构：用父类指针 delete 子类对象时，子类析构才会被调用
    virtual ~InputSourceService() {}

    // 一句话描述这份数据从哪来的，写进 result.inputDescription
    virtual std::string describe() const = 0;

    // 产出全部来客记录
    virtual std::vector<entity::InputRecord> prepare(const entity::SimulationConfig& cfg) = 0;

    // 一步到位的静态方法：按配置随机生成 count 个客户
    // （敏感性分析每轮都要重新生成一批人，用这个最方便）
    static std::vector<entity::InputRecord> random(const entity::SimulationConfig& cfg,
                                                   int count);
};

} // service
} // bank
} // neu