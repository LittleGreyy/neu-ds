#include <iostream>

#include "bank/types.h"
#include "ui/menu.h"

int main() {
    std::cout << "neu-ds / A3 银行业务模拟（基本任务阶段）\n";
    std::cout << "一般业务上限 " << bank::kGeneralServiceLimit
              << " 分钟，特殊业务上限 " << bank::kSpecialServiceLimit << " 分钟\n";

    // 口径自检：逗留 = 离开 - 到达，等待 = 开始办理 - 到达，两者不能混用
    bank::Customer c;
    c.arriveTime = 10;
    c.startTime = 14;
    c.leaveTime = 19;
    std::cout << "示例：等待 " << c.waitTime() << " 分钟，逗留 "
              << c.stayTime() << " 分钟\n";

    std::cout << "框架已就绪，请按 docs/任务清单.md 分头补全 TODO。\n";
    return 0;
}
