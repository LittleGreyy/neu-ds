#pragma once

#include <cstddef>
#include <vector>

#include "bank/types.h"

namespace bank {

// 课题要求 (1) 有序链表：按 arriveTime 有序的客户总表。
// 用途：按时间范围查询、按取号查客户状态、保证叫号顺序可追溯。
// TODO(甲)：补全下列运算，并注意释放结点、避免内存泄漏。
class OrderedCustomerList {
public:
    OrderedCustomerList() = default;
    ~OrderedCustomerList();
    OrderedCustomerList(const OrderedCustomerList&) = delete;
    OrderedCustomerList& operator=(const OrderedCustomerList&) = delete;

    void insert(const Customer& c);                          // 按 arriveTime 有序插入
    bool removeById(int id);
    const Customer* findById(int id) const;
    std::vector<Customer> rangeByArrive(int lo, int hi) const; // [lo, hi]
    std::size_t size() const noexcept;
    void clear();

private:
    struct Node {
        Customer value;
        Node* next = nullptr;
    };
    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace bank
