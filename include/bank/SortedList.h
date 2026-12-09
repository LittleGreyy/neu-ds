// SortedList.h —— 有序单链表（课程要求的核心数据结构之一）
//
// 用途：
//   1) 事件表：按“事件发生时刻”升序保存待处理事件，模拟主循环每次取表头，
//      即得到“下一个最早发生的事件”，无需对整个事件集合排序。
//   2) 统计排行：按逗留时间降序保存客户指针，用于 Top-N 榜单。
//
// 为什么不用 std::priority_queue？
//   - 需求明确要求“有序链表”，且链表插入代价 O(n) 在事件数不大时完全可接受；
//   - 链表支持在模拟推进过程中“遍历当前快照”，便于调试与可视化；
//   - 同键值采用稳定插入（后到者排在后面），保证同一时刻到达的客户按取号
//     顺序处理，这是“叫号公平性”的前提。
#pragma once

#include <cstddef>
#include <utility>

namespace bank {

template <typename T>
class SortedList {
public:
    struct Node {
        T value;
        Node* next = nullptr;
    };

    SortedList() = default;
    ~SortedList() { clear(); }

    SortedList(const SortedList&) = delete;
    SortedList& operator=(const SortedList&) = delete;

    // 按 less 关系插入，保持整体有序。
    // 稳定性：遇到相等元素时继续后移，新元素插在所有相等元素之后（FIFO）。
    // 复杂度：O(n) 定位 + O(1) 链接。
    template <typename Less>
    void insert(const T& value, Less less) {
        Node* node = new Node{value, nullptr};
        if (head_ == nullptr || less(value, head_->value)) {
            node->next = head_;
            head_ = node;
        } else {
            Node* cur = head_;
            while (cur->next != nullptr && !less(value, cur->next->value)) {
                cur = cur->next;
            }
            node->next = cur->next;
            cur->next = node;
        }
        ++size_;
    }

    const T& front() const { return head_->value; }
    T& front() { return head_->value; }

    T popFront() {
        Node* old = head_;
        T value = old->value;
        head_ = old->next;
        delete old;
        --size_;
        return value;
    }

    // 只保留前 maxSize 个元素（配合降序 less 实现 Top-N）。
    void truncate(std::size_t maxSize) {
        if (size_ <= maxSize) return;
        Node* cur = head_;
        for (std::size_t i = 1; i < maxSize && cur != nullptr; ++i) {
            cur = cur->next;
        }
        if (cur == nullptr) return;
        Node* rest = cur->next;
        cur->next = nullptr;
        while (rest != nullptr) {
            Node* nxt = rest->next;
            delete rest;
            rest = nxt;
            --size_;
        }
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            fn(cur->value);
        }
    }

    void clear() {
        while (head_ != nullptr) {
            Node* nxt = head_->next;
            delete head_;
            head_ = nxt;
        }
        size_ = 0;
    }

private:
    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace bank
