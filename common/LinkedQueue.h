#pragma once
// 乙 · S2 仿真与派号域 / common 横切
// 手写链式队列（模板）：叫号队列，支持 removeIf 做派号回收。
// 数据结构课设核心：单链表 + 尾指针，不使用 std::queue / std::deque。
#include <cstddef>

namespace neu::bank::common {

template <typename T>
class LinkedQueue {
public:
    struct Node {
        T value;
        Node* next = nullptr;
        explicit Node(const T& v) : value(v) {}
    };

    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;
    ~LinkedQueue() { clear(); }

    void push(const T& value) {
        Node* n = new Node(value);
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++size_;
    }

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return size_; }
    const T& front() const { return head_->value; }

    T pop() {
        Node* old = head_;
        T v = old->value;
        head_ = head_->next;
        if (!head_) tail_ = nullptr;
        delete old;
        --size_;
        return v;
    }

    template <typename Pred>
    std::size_t removeIf(Pred pred) {
        std::size_t removed = 0;
        Node** cur = &head_;
        while (*cur) {
            if (pred((*cur)->value)) {
                Node* old = *cur;
                *cur = old->next;
                if (old == tail_) tail_ = nullptr;
                delete old;
                --size_;
                ++removed;
            } else {
                cur = &(*cur)->next;
            }
        }
        // tail_ 复位到最后一个节点
        if (!head_) tail_ = nullptr;
        else {
            Node* p = head_;
            while (p->next) p = p->next;
            tail_ = p;
        }
        return removed;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* p = head_; p; p = p->next) fn(p->value);
    }

    void clear() { while (head_) pop(); }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace neu::bank::common
