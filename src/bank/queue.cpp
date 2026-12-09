#include "bank/queue.h"

// 框架提供的最小可用实现；TODO(甲)：可改为自实现链式队列，并补空队列的健壮处理。
namespace bank {

void CustomerQueue::push(const Customer& c) { data_.push_back(c); }

Customer CustomerQueue::pop() {
    if (data_.empty()) return Customer{};
    Customer c = data_.front();
    data_.pop_front();
    return c;
}

const Customer& CustomerQueue::front() const {
    static const Customer dummy{};
    return data_.empty() ? dummy : data_.front();
}

bool CustomerQueue::empty() const noexcept { return data_.empty(); }
std::size_t CustomerQueue::size() const noexcept { return data_.size(); }
void CustomerQueue::clear() { data_.clear(); }

} // namespace bank
