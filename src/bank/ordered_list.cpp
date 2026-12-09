#include "bank/ordered_list.h"

// 框架提供的最小可用实现；TODO 处由甲按 docs/任务清单.md 补全与强化。
namespace bank {

OrderedCustomerList::~OrderedCustomerList() { clear(); }

void OrderedCustomerList::insert(const Customer& c) {
    // 按 arriveTime 有序插入；同刻按取号顺序追加在后
    Node* n = new Node{c, nullptr};
    if (!head_ || c.arriveTime < head_->value.arriveTime) {
        n->next = head_;
        head_ = n;
    } else {
        Node* p = head_;
        while (p->next && p->next->value.arriveTime <= c.arriveTime) p = p->next;
        n->next = p->next;
        p->next = n;
    }
    ++size_;
}

bool OrderedCustomerList::removeById(int id) {
    Node* p = head_;
    Node* prev = nullptr;
    while (p) {
        if (p->value.id == id) {
            if (prev) prev->next = p->next;
            else head_ = p->next;
            delete p;
            --size_;
            return true;
        }
        prev = p;
        p = p->next;
    }
    return false;
}

const Customer* OrderedCustomerList::findById(int id) const {
    for (Node* p = head_; p; p = p->next) {
        if (p->value.id == id) return &p->value;
    }
    return nullptr;
}

std::vector<Customer> OrderedCustomerList::rangeByArrive(int lo, int hi) const {
    std::vector<Customer> out;
    for (Node* p = head_; p; p = p->next) {
        if (p->value.arriveTime > hi) break;   // 有序，可提前结束
        if (p->value.arriveTime >= lo) out.push_back(p->value);
    }
    return out;
}

std::size_t OrderedCustomerList::size() const noexcept { return size_; }

void OrderedCustomerList::clear() {
    Node* p = head_;
    while (p) {
        Node* next = p->next;
        delete p;
        p = next;
    }
    head_ = nullptr;
    size_ = 0;
}

} // namespace bank
