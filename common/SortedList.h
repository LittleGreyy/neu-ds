#pragma once
// 甲 · S1 输入与配置域 / common 横切
// 手写有序链表（模板）：按 Less 升序、稳定插入，用于事件表与 Top-N 排行。
// 数据结构课设核心：链式存储，不使用 std::list / std::sort。
#include <cstddef>
#include <functional>

namespace neu::bank::common {

template <typename T, typename Less = std::less<T>>
class SortedList {
public:
    struct Node {
        T value;
        Node* next = nullptr;
        explicit Node(const T& v) : value(v) {}
    };

    SortedList() = default;
    SortedList(const SortedList&) = delete;
    SortedList& operator=(const SortedList&) = delete;
    ~SortedList() { clear(); }

    // 稳定插入：相等元素保持先来后到（新元素插在相等段之后）
    void insert(const T& value) {
        Node* n = new Node(value);
        Node** cur = &head_;
        while (*cur && !less_(value, (*cur)->value)) {
            cur = &(*cur)->next;
        }
        n->next = *cur;
        *cur = n;
        ++size_;
    }

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return size_; }
    const T& front() const { return head_->value; }

    void popFront() {
        if (!head_) return;
        Node* old = head_;
        head_ = head_->next;
        delete old;
        --size_;
    }

    // 只保留前 n 个（Top-N 剪枝）
    void truncate(std::size_t n) {
        Node* p = head_;
        std::size_t i = 0;
        while (p && i < n) { p = p->next; ++i; }
        while (p) {
            Node* old = p;
            p = p->next;
            delete old;
            --size_;
        }
        if (i == 0) head_ = nullptr;
        else {
            Node* last = head_;
            for (std::size_t k = 1; k < n; ++k) last = last->next;
            last->next = nullptr;
        }
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* p = head_; p; p = p->next) fn(p->value);
    }

    void clear() { while (head_) popFront(); }

    Node* head() { return head_; }
    const Node* head() const { return head_; }

private:
    Node* head_ = nullptr;
    std::size_t size_ = 0;
    Less less_{};
};

} // namespace neu::bank::common
