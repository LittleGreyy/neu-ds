#include "bank/input.h"

#include <fstream>
#include <random>
#include <sstream>

// 框架提供的三种输入最小实现；TODO(甲)：补全重复取号、非法字符、字段缺失、
// 业务类型非法、窗口数校验等，见 docs/任务清单.md 第五节。
namespace bank {

std::vector<Customer> InputSource::fromRandom(const Config& cfg, int count) {
    std::mt19937 rng(cfg.seed);
    std::vector<Customer> out;
    out.reserve(count);
    int t = 0;
    for (int i = 0; i < count; ++i) {
        t += 1 + int(rng() % 5);                       // 到达间隔
        if (t >= cfg.openMinutes) break;
        Customer c;
        c.id = i + 1;
        c.arriveTime = t;
        c.type = (rng() % 4 == 0) ? BusinessType::Special : BusinessType::General;
        const int limit = (c.type == BusinessType::Special)
                              ? cfg.specialLimit : cfg.generalLimit;
        c.serviceTime = 1 + int(rng() % static_cast<unsigned>(limit));
        c.state = CustomerState::Waiting;
        out.push_back(c);
    }
    return out;
}

std::vector<Customer> InputSource::fromFile(const std::string& path, const Config& cfg) {
    std::ifstream in(path);
    std::vector<Customer> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        Customer c = fromManualLine(line, cfg);
        std::string err;
        if (validate(c, cfg, &err)) out.push_back(c);
        // TODO(甲): 校验失败的行要记录并提示，不能直接丢弃
    }
    return out;
}

Customer InputSource::fromManualLine(const std::string& line, const Config& cfg) {
    std::istringstream iss(line);
    Customer c;
    char type = 'G';
    if (iss >> c.id >> c.arriveTime >> type >> c.serviceTime) {
        c.type = (type == 'S' || type == 's') ? BusinessType::Special
                                              : BusinessType::General;
        c.state = CustomerState::Waiting;
    }
    (void)cfg;
    return c;
}

bool InputSource::validate(const Customer& c, const Config& cfg, std::string* error) {
    auto fail = [error](const char* msg) {
        if (error) *error = msg;
        return false;
    };
    if (c.id <= 0) return fail("取号非法");
    if (c.serviceTime <= 0) return fail("办理时长必须为正");
    const int limit = (c.type == BusinessType::Special)
                          ? cfg.specialLimit : cfg.generalLimit;
    if (c.serviceTime > limit) return fail("办理时长超过该类业务上限");
    if (c.arriveTime < 0 || c.arriveTime >= cfg.openMinutes)
        return fail("到达时间越界");
    if (error) error->clear();
    return true;
}

} // namespace bank
