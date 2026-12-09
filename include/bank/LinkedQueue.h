// LinkedQueue.h —— 链式队列（课程要求的核心数据结构之二）
//
// 用途：叫号队列。一般业务、特殊业务各一条独立队列，先到先服务（FIFO）。
//
// 为什么不用 std::queue？
//   - 排队区需要“遍历全部等候客户”以支持查询、队长统计、可视化；
//   - 需要按条件删除（例如客户取消取号），std::queue 不提供迭代能力；
//   - 显式实现便于在报告中说明入队/出队/判空的复杂度与边界。
//
// 复杂度：push/pop/front 均为 O(1)；removeIf 为 O(n)。
#pragma once

#include <cstddef>

namespace bank {

template <typename T>
class LinkedQueue {
public:
    struct Node {
        T value;
        Node* next = nullptr;
    };

    LinkedQueue() = default;
    ~LinkedQueue() { clear(); }

    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void push(const T& value) {
        Node* node = new Node{value, nullptr};
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    // 调用前必须保证非空（调用方负责判空，与 STL 语义一致）。
    T pop() {
        Node* old = head_;
        T value = old->value;
        head_ = old->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete old;
        --size_;
        return value;
    }

    T& front() { return head_->value; }
    const T& front() const { return head_->value; }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            fn(cur->value);
        }
    }

    // 按谓词删除元素，返回删除个数（用于“客户取消取号 / 更正数据”）。
    template <typename Pred>
    std::size_t removeIf(Pred pred) {
        std::size_t removed = 0;
        while (head_ != nullptr && pred(head_->value)) {
            Node* old = head_;
            head_ = old->next;
            delete old;
            --size_;
            ++removed;
        }
        Node* cur = head_;
        while (cur != nullptr && cur->next != nullptr) {
            if (pred(cur->next->value)) {
                Node* victim = cur->next;
                cur->next = victim->next;
                delete victim;
                --size_;
                ++removed;
            } else {
                cur = cur->next;
            }
        }
        if (head_ == nullptr) {
            tail_ = nullptr;
        } else {
            tail_ = head_;
            while (tail_->next != nullptr) tail_ = tail_->next;
        }
        return removed;
    }

    void clear() {
        while (head_ != nullptr) {
            Node* nxt = head_->next;
            delete head_;
            head_ = nxt;
        }
        tail_ = nullptr;
        size_ = 0;
    }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace bank
