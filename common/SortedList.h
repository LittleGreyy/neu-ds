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
    // 注意 n 比链表长度大时什么都不用删，n 等于 0 就是清空
    void truncate(std::size_t n) {
        if (n == 0) { clear(); return; }
        if (n >= size_) return;

        // p 走到第 n 个结点
        Node* p = head_;
        for (std::size_t i = 1; i < n; ++i) p = p->next;

        // 第 n+1 个结点开始全部删掉
        Node* rest = p->next;
        p->next = nullptr;
        while (rest) {
            Node* old = rest;
            rest = rest->next;
            delete old;
            --size_;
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
