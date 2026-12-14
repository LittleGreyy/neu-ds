#pragma once
// =============================================================================
// common/SortedList.h
// 手写有序链表（模板类）—— 数据结构课设要求：不许用 std::list / std::sort
// -----------------------------------------------------------------------------
// 【这个类是干什么的】
//   一条始终按从小到大排好序的单链表。每次 insert 时找到正确位置插进去，
//   所以任何时候从头到尾走一遍，拿到的都是有序的。
//   本项目用它装「事件表」（到达事件按时间排序）和「批次客户」（按到达时间排序）。
//
// 【为什么不用数组 + 排序】
//   课设要考链表。而且链表插入不用挪动后面的元素，插一个元素只改两个指针。
//
// 【稳定插入是什么意思】
//   两个元素「一样大」时，先插入的排在前面，后插入的排在后面。
//   本项目里同 1 分钟到达的两个客户，就靠这个保证先到先服务。
//
// 【大一版说明】
//   · 只支持一种比较方式：元素类型必须能写 a < b（也就是要有 operator<）。
//     原版用第二个模板参数 Less = std::less<T> 传比较器，这里去掉，
//     少一层模板，读起来简单。
//   · 删掉了 forEach（要传函数，属于模板高阶用法），
//     改成公开 head() 返回头指针，调用方自己用 while 循环遍历。
//   · 二级指针 Node** 是插入的核心技巧，注释里已逐步写清。
// =============================================================================

#include <cstddef>   // NULL

namespace neu {
namespace bank {
namespace common {

template <typename T>
class SortedList {
public:
    struct Node {
        T value;
        Node* next;

        Node(const T& v) {
            value = v;
            next = NULL;
        }
    };

    SortedList() {
        head_ = NULL;
        count_ = 0;
    }

    ~SortedList() {
        clear();
    }

    // 禁止拷贝：两个对象指向同一串节点，析构时会重复 delete
    SortedList(const SortedList&) = delete;
    SortedList& operator=(const SortedList&) = delete;

    // -------------------------------------------------------------------------
    // 插入一个元素，插到「第一个比它大的元素」前面。
    //
    // 用二级指针 Node** cur 的理由（这是链表最漂亮的一招）：
    //   cur 指向的是「某个指针变量本身」，一开始是 &head_，
    //   往后走就变成 &(前一个节点的 next)。
    //   这样「插在头部」和「插在中间」用的是同一句代码：
    //       node->next = *cur;   *cur = node;
    //   如果不用二级指针，插头部就得单独写一个 if 分支。
    //
    // 循环条件 !(value < (*cur)->value) 的意思是「还没到该插的位置」：
    //   · 当前元素比 value 小或相等 → 继续往后走；
    //   · 遇到第一个比 value 大的元素 → 停，插在它前面。
    //   注意相等时也往后走，所以相等的元素会排在后面 —— 这就是「稳定」。
    // -------------------------------------------------------------------------
    void insert(const T& value) {
        Node* node = new Node(value);

        Node** cur = &head_;
        while (*cur != NULL && !(value < (*cur)->value)) {
            cur = &((*cur)->next);
        }
        node->next = *cur;
        *cur = node;

        count_ = count_ + 1;
    }

    bool empty() const {
        return head_ == NULL;
    }

    int size() const {
        return count_;
    }

    // 最小值（链表有序，头节点就是最小值）。调用前要保证非空。
    const T& front() const {
        return head_->value;
    }

    // 删掉最小值
    void popFront() {
        if (head_ == NULL) return;
        Node* old = head_;
        head_ = head_->next;
        delete old;
        count_ = count_ - 1;
    }

    // -------------------------------------------------------------------------
    // 只保留前 n 个元素，后面的全删掉（Top-N 排行用）。
    // 用法：先把所有元素插进来，再 truncate(10)，就只剩前 10 个。
    // -------------------------------------------------------------------------
    void truncate(int n) {
        if (n < 0) n = 0;

        // 第一步：从第 n 个位置往后，把节点全部 delete
        Node* p = head_;
        int i = 0;
        while (p != NULL && i < n) {
            p = p->next;
            i = i + 1;
        }
        while (p != NULL) {
            Node* old = p;
            p = p->next;
            delete old;
            count_ = count_ - 1;
        }

        // 第二步：把第 n 个节点的 next 置空，链表才算真正截断
        if (n == 0) {
            head_ = NULL;
        } else {
            Node* last = head_;
            int k = 1;
            while (last != NULL && k < n) {
                last = last->next;
                k = k + 1;
            }
            if (last != NULL) {
                last->next = NULL;
            }
        }
    }

    // 头指针。给调用方遍历用：
    //   Node* p = list.head();
    //   while (p != NULL) { 用 p->value; p = p->next; }
    Node* head() { return head_; }
    const Node* head() const { return head_; }

    // 清空
    void clear() {
        while (head_ != NULL) {
            Node* old = head_;
            head_ = head_->next;
            delete old;
        }
        count_ = 0;
    }

private:
    Node* head_;   // 头节点（最小值）
    int count_;    // 元素个数
};

} // common
} // bank
} // neu