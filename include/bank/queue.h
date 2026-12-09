#pragma once

#include <cstddef>
#include <deque>

#include "bank/types.h"

namespace bank {

// 课题要求 (1) 队列：一般业务、特殊业务各一条叫号队列（等候区）。
// 骨架给出可编译的最小实现；TODO(甲)：如需体现数据结构实现，
// 可改为自实现链式队列（不依赖 std::deque），并补充空队列的健壮处理。
class CustomerQueue {
public:
    void push(const Customer& c);
    Customer pop();
    const Customer& front() const;
    bool empty() const noexcept;
    std::size_t size() const noexcept;
    void clear();

private:
    std::deque<Customer> data_;
};

} // namespace bank
