#ifndef MYSTL_QUEUE_H
#define MYSTL_QUEUE_H

#include "vector.h"
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mystl {

// 队列：基于自编 vector 的循环数组实现，避免出队时整体搬移
template <typename T>
class queue {
    vector<T> data_;
    std::size_t front_ = 0;
    std::size_t count_ = 0;

    void grow() {
        std::size_t cap = data_.capacity();
        std::size_t newCap = cap == 0 ? 4 : cap * 2;
        vector<T> nd(newCap);
        for (std::size_t i = 0; i < count_; ++i) nd[i] = std::move(data_[(front_ + i) % cap]);
        data_.swap(nd);
        front_ = 0;
    }

public:
    bool empty() const noexcept { return count_ == 0; }
    std::size_t size() const noexcept { return count_; }

    void enqueue(const T& value) {
        if (count_ == data_.capacity()) grow();
        std::size_t cap = data_.capacity();
        if (data_.size() < cap) data_.resize(cap);
        data_[(front_ + count_) % cap] = value;
        ++count_;
    }

    void push(const T& value) { enqueue(value); }

    void dequeue() {
        if (count_ == 0) throw std::out_of_range("mystl::queue::dequeue");
        std::size_t cap = data_.capacity();
        data_[(front_) % cap] = T();
        front_ = (front_ + 1) % cap;
        --count_;
    }

    void pop() { dequeue(); }

    T& front() {
        if (count_ == 0) throw std::out_of_range("mystl::queue::front");
        return data_[front_ % data_.capacity()];
    }
    const T& front() const {
        if (count_ == 0) throw std::out_of_range("mystl::queue::front");
        return data_[front_ % data_.capacity()];
    }

    T& back() {
        if (count_ == 0) throw std::out_of_range("mystl::queue::back");
        std::size_t cap = data_.capacity();
        return data_[(front_ + count_ - 1) % cap];
    }
};

} // namespace mystl

#endif
