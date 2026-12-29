#ifndef MYSTL_BINARY_HEAP_H
#define MYSTL_BINARY_HEAP_H

#include "vector.h"
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {

// 完全二叉堆优先级队列（与 std::priority_queue 相同的比较约定）
// comp(a, b) 为 true 表示 a 的优先级低于 b；std::less<T> 时顶为最大值，
// 传入 std::greater<T> 或自定义“大于”比较器时顶为最小值。
template <typename T, typename Compare = std::less<T>>
class binary_heap {
    vector<T> heap_;
    Compare comp_;

    void sift_up(std::size_t i) {
        while (i > 0) {
            std::size_t p = (i - 1) / 2;
            if (!comp_(heap_[p], heap_[i])) break;
            std::swap(heap_[i], heap_[p]);
            i = p;
        }
    }

    void sift_down(std::size_t i) {
        const std::size_t n = heap_.size();
        while (true) {
            std::size_t best = i;
            std::size_t l = 2 * i + 1, r = l + 1;
            if (l < n && comp_(heap_[best], heap_[l])) best = l;
            if (r < n && comp_(heap_[best], heap_[r])) best = r;
            if (best == i) break;
            std::swap(heap_[i], heap_[best]);
            i = best;
        }
    }

public:
    explicit binary_heap(Compare comp = Compare()) : comp_(comp) {}
    explicit binary_heap(const vector<T>& items, Compare comp = Compare()) : comp_(comp) {
        for (std::size_t i = 0; i < items.size(); ++i) heap_.push_back(items[i]);
        for (std::size_t i = heap_.size() / 2; i-- > 0;) sift_down(i);
    }

    bool empty() const noexcept { return heap_.empty(); }
    std::size_t size() const noexcept { return heap_.size(); }
    const T& top() const {
        if (heap_.empty()) throw std::out_of_range("mystl::binary_heap::top");
        return heap_[0];
    }

    void push(const T& value) {
        heap_.push_back(value);
        sift_up(heap_.size() - 1);
    }

    void push(T&& value) {
        heap_.push_back(std::move(value));
        sift_up(heap_.size() - 1);
    }

    void pop() {
        if (heap_.empty()) throw std::out_of_range("mystl::binary_heap::pop");
        heap_[0] = std::move(heap_.back());
        heap_.pop_back();
        if (!heap_.empty()) sift_down(0);
    }

    T extract() {
        T ret = std::move(top());
        pop();
        return ret;
    }

    void clear() noexcept { heap_.clear(); }
};

} // namespace mystl

#endif
