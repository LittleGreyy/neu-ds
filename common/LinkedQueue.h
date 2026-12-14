#pragma once
// =============================================================================
// common/LinkedQueue.h
// 手写链式队列（模板类）—— 数据结构课设要求：不许用 std::queue / std::deque
// -----------------------------------------------------------------------------
// 【这个类是干什么的】
//   一个先进先出（FIFO）的队列，用单链表实现。
//   本项目里它表示「叫号队列」：客户按到达顺序排队，窗口从队头取人。
//
// 【为什么用链表而不是数组】
//   数组队列出队要把后面所有元素往前挪，O(n)；链表只动两个指针。
//   本队列同时保存 head_（队头）和 tail_（队尾），
//   所以「入队」和「出队」都是 O(1)。
//
// 【大一版说明】
//   · 只保留用得到的方法：push / pop / front / empty / size / clear。
//     原版还有 removeIf 和 forEach（要传函数/模板参数），本项目根本没用，
//     这里删掉，代码短一半，也不会有「看不懂的模板参数」。
//   · 节点用 new / delete 手动管理，析构函数里统一 clear()。
//   · 禁止拷贝：链式结构一拷贝，两个对象就会指向同一串节点，
//     析构时同一块内存被 delete 两次，程序直接崩。
//
// 【怎么用】
//   common::LinkedQueue<int> q;
//   q.push(3);                 // 入队
//   int x = q.pop();           // 出队（调用前必须 !q.empty()）
//   int y = q.front();         // 看队头但不删
// =============================================================================

#include <cstddef>   // NULL

namespace neu {
namespace bank {
namespace common {

// T 是队列里存的元素类型。写 LinkedQueue<int> 就是存整数。
template <typename T>
class LinkedQueue {
public:
    // 链表节点：存一个值 + 指向下一个节点的指针
    struct Node {
        T value;
        Node* next;

        Node(const T& v) {
            value = v;
            next = NULL;
        }
    };

    // 构造函数：一开始队列是空的
    LinkedQueue() {
        head_ = NULL;
        tail_ = NULL;
        count_ = 0;
    }

    // 析构函数：把剩下的节点全部 delete 掉，否则内存泄漏
    ~LinkedQueue() {
        clear();
    }

    // 禁止拷贝（函数体不用写，写了编译器也不让调）
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    // -------------------------------------------------------------------------
    // 入队：新节点接在队尾
    // -------------------------------------------------------------------------
    void push(const T& value) {
        Node* node = new Node(value);
        if (tail_ == NULL) {
            // 空队列：新节点既是队头也是队尾
            head_ = node;
        } else {
            tail_->next = node;
        }
        tail_ = node;
        count_ = count_ + 1;
    }

    // -------------------------------------------------------------------------
    // 出队：摘掉队头节点，返回它的值。
    // 注意：调用前必须保证队列非空，空队列调用 front()/pop() 会读空指针。
    // -------------------------------------------------------------------------
    T pop() {
        Node* old = head_;
        T value = old->value;
        head_ = head_->next;
        if (head_ == NULL) {
            // 删完最后一个，队尾也要置空，否则 tail_ 会指向已释放的内存
            tail_ = NULL;
        }
        delete old;
        count_ = count_ - 1;
        return value;
    }

    bool empty() const {
        return head_ == NULL;
    }

    // 队列里有多少个元素（原来返回 std::size_t，这里用 int 更好写）
    int size() const {
        return count_;
    }

    // 看一眼队头的值，不删除
    const T& front() const {
        return head_->value;
    }

    // 清空：从头到尾逐个 delete
    void clear() {
        while (head_ != NULL) {
            Node* old = head_;
            head_ = head_->next;
            delete old;
        }
        tail_ = NULL;
        count_ = 0;
    }

private:
    Node* head_;    // 队头（出队从这里出）
    Node* tail_;    // 队尾（入队从这里接）
    int count_;     // 元素个数
};

} // common
} // bank
} // neu