#ifndef MYSTL_VECTOR_H
#define MYSTL_VECTOR_H

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace mystl {

// 自编动态数组：连续存储、均摊 O(1) 尾插、支持随机访问
template <typename T>
class vector {
public:
    using value_type = T;
    using iterator = T*;
    using const_iterator = const T*;
    using size_type = std::size_t;

    vector() = default;

    explicit vector(size_type n) { resize(n); }

    vector(size_type n, const T& value) { resize(n, value); }

    vector(std::initializer_list<T> init) { reserve(init.size()); for (const auto& v : init) push_back(v); }

    vector(const vector& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
        size_ = other.size_;
    }

    vector(vector&& other) noexcept
        : data_(other.data_), size_(other.size_), cap_(other.cap_) {
        other.data_ = nullptr;
        other.size_ = other.cap_ = 0;
    }

    vector& operator=(const vector& other) {
        if (this != &other) {
            vector tmp(other);
            swap(tmp);
        }
        return *this;
    }

    vector& operator=(vector&& other) noexcept {
        if (this != &other) {
            clear();
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            cap_ = other.cap_;
            other.data_ = nullptr;
            other.size_ = other.cap_ = 0;
        }
        return *this;
    }

    ~vector() { delete[] data_; }

    void swap(vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(cap_, other.cap_);
    }

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return cap_; }
    bool empty() const noexcept { return size_ == 0; }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }

    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend() const noexcept { return data_ + size_; }

    T& operator[](size_type i) noexcept { return data_[i]; }
    const T& operator[](size_type i) const noexcept { return data_[i]; }

    T& at(size_type i) {
        if (i >= size_) throw std::out_of_range("mystl::vector::at");
        return data_[i];
    }
    const T& at(size_type i) const {
        if (i >= size_) throw std::out_of_range("mystl::vector::at");
        return data_[i];
    }

    T& front() noexcept { return data_[0]; }
    const T& front() const noexcept { return data_[0]; }
    T& back() noexcept { return data_[size_ - 1]; }
    const T& back() const noexcept { return data_[size_ - 1]; }

    void reserve(size_type newCap) {
        if (newCap <= cap_) return;
        T* nd = new T[newCap];
        for (size_type i = 0; i < size_; ++i) nd[i] = std::move(data_[i]);
        delete[] data_;
        data_ = nd;
        cap_ = newCap;
    }

    void resize(size_type n) { resize(n, T()); }

    void resize(size_type n, const T& value) {
        if (n > cap_) reserve(n);
        for (size_type i = size_; i < n; ++i) data_[i] = value;
        size_ = n;
    }

    void push_back(const T& value) {
        if (size_ == cap_) reserve(cap_ == 0 ? 1 : cap_ * 2);
        data_[size_++] = value;
    }

    void push_back(T&& value) {
        if (size_ == cap_) reserve(cap_ == 0 ? 1 : cap_ * 2);
        data_[size_++] = std::move(value);
    }

    void pop_back() {
        if (size_ == 0) throw std::out_of_range("mystl::vector::pop_back");
        --size_;
    }

    iterator insert(iterator pos, const T& value) {
        size_type idx = static_cast<size_type>(pos - data_);
        if (idx > size_) throw std::out_of_range("mystl::vector::insert");
        if (size_ == cap_) reserve(cap_ == 0 ? 1 : cap_ * 2);
        for (size_type i = size_; i > idx; --i) data_[i] = std::move(data_[i - 1]);
        data_[idx] = value;
        ++size_;
        return data_ + idx;
    }

    iterator erase(iterator pos) {
        size_type idx = static_cast<size_type>(pos - data_);
        if (idx >= size_) throw std::out_of_range("mystl::vector::erase");
        for (size_type i = idx; i + 1 < size_; ++i) data_[i] = std::move(data_[i + 1]);
        --size_;
        return data_ + idx;
    }

    void assign(size_type n, const T& value) {
        if (n > cap_) reserve(n);
        for (size_type i = 0; i < n; ++i) data_[i] = value;
        size_ = n;
    }

    void clear() noexcept { size_ = 0; }

private:
    T* data_ = nullptr;
    size_type size_ = 0;
    size_type cap_ = 0;
};

} // namespace mystl

#endif
