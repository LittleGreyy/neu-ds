// 装配入口：不属于四层，仅按依赖方向把四层串起来做一次冒烟演示。
// view 层本次冻结，因此这里直接用 Service 的结果打印，不实现界面。
#include <iostream>

#include "common/LinkedQueue.h"
#include "common/SortedList.h"
#include "entity/SimulationConfig.h"
#include "service/BankService.h"
#include "service/InputSourceService.h"
#include "service/StatisticsService.h"

int main() {
    using namespace neu::bank;

    std::cout << "==== neu-ds / 银行客户业务模拟（C++17 四层架构）====\n";
    std::cout << "entity  -> dao  -> service  -> view(冻结)\n";
    std::cout << "common  : SortedList(甲) / LinkedQueue(乙) 横切支撑\n";
    std::cout << "storage : MySQL 8.0 (bank_sim)，DataGrip 管理\n\n";

    entity::SimulationConfig cfg;
    cfg.windowCount = 4;
    cfg.specialWindowCount = 1;
    cfg.openMinute = 0;
    cfg.closeMinute = 480;
    cfg.seed = 20261209;

    service::BankService bank(cfg);
    auto customers = service::InputSourceService::random(cfg, 20);
    bank.loadRecords(customers);
    entity::SimulationResult result = bank.run();

    service::StatisticsService stats;
    entity::SimulationReport report = stats.buildReport(result);

    std::cout << "到达客户 : " << report.totalArrived << "\n";
    std::cout << "已办理   : " << report.totalServed << "\n";
    std::cout << "未办完   : " << report.totalUnserved << "\n";
    std::cout << "平均逗留 : " << report.all.avgDwell() << " 分钟\n";
    return 0;
}
