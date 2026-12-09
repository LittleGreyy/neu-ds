#include <cassert>
#include <iostream>

#include "bank/types.h"
#include "ui/stats.h"

int main() {
    using namespace bank;

    // 课题要求 (3)：逗留时间含等待 + 办理，不能拿等待时间顶替
    Customer c;
    c.arriveTime = 10;
    c.startTime = 14;
    c.leaveTime = 19;
    assert(c.stayTime() == 9);
    assert(c.waitTime() == 4);
    assert(c.stayTime() != c.waitTime());

    // 课题要求 (4)：特殊窗口空闲可办一般业务；一般窗口不办特殊业务
    Window special;
    special.type = WindowType::Special;
    assert(special.canServe(BusinessType::General));
    assert(special.canServe(BusinessType::Special));
    Window general;
    general.type = WindowType::General;
    assert(general.canServe(BusinessType::General));
    assert(!general.canServe(BusinessType::Special));

    assert(kGeneralServiceLimit == 5 && kSpecialServiceLimit == 15);

    ClassStats s;
    s.count = 2;
    s.totalStay = 18;
    assert(s.avgStay() == 9.0);

    std::cout << "A3 基础自检通过（逗留/等待口径、窗口静态支援规则、常量、统计口径）\n";
    return 0;
}
