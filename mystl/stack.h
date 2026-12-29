#ifndef MYSTL_STACK_H
#define MYSTL_STACK_H

#include "vector.h"
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mystl {

// 栈：基于自编 vector 的后进先出容器适配器
template <typename T>
class stack {
    vector<T> data_;
public:
    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }
    void pop() {
        if (data_.empty()) throw std::out_of_range("mystl::stack::pop");
        data_.pop_back();
    }
    T& top() {
        if (data_.empty()) throw std::out_of_range("mystl::stack::top");
        return data_.back();
    }
    const T& top() const {
        if (data_.empty()) throw std::out_of_range("mystl::stack::top");
        return data_.back();
    }
    void clear() noexcept { data_.clear(); }
};

} // namespace mystl

#endif
