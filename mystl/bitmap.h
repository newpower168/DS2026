#ifndef MYSTL_BITMAP_H
#define MYSTL_BITMAP_H

#include "vector.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace mystl {

// 位图：以 64 位字块存储位串，并记录有效位数（valid length）
class bitmap {
    vector<std::uint64_t> words_;
    std::size_t bits_ = 0;

    void ensure(std::size_t n) {
        std::size_t need = (n + 63) / 64;
        if (need > words_.size()) words_.resize(need, 0);
    }

public:
    bitmap() = default;
    explicit bitmap(std::size_t n) { resize(n); }

    std::size_t size() const noexcept { return bits_; }
    bool empty() const noexcept { return bits_ == 0; }

    void resize(std::size_t n) {
        ensure(n);
        bits_ = n;
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) words_[i] = 0;
        bits_ = 0;
    }

    void set(std::size_t pos, bool bit = true) {
        if (pos >= bits_) resize(pos + 1);
        std::uint64_t mask = std::uint64_t(1) << (pos & 63);
        if (bit) words_[pos >> 6] |= mask;
        else words_[pos >> 6] &= ~mask;
    }

    bool test(std::size_t pos) const {
        if (pos >= bits_) return false;
        return ((words_[pos >> 6] >> (pos & 63)) & 1) != 0;
    }

    bool operator[](std::size_t pos) const { return test(pos); }

    void push_back(bool bit) { set(bits_, bit); }

    // 追加另一段位串（用于编码时拼接各字符码字）
    void append(const bitmap& other) {
        ensure(bits_ + other.bits_);
        for (std::size_t i = 0; i < other.bits_; ++i) {
            std::size_t dst = bits_ + i;
            if (other.test(i)) words_[dst >> 6] |= std::uint64_t(1) << (dst & 63);
            else words_[dst >> 6] &= ~(std::uint64_t(1) << (dst & 63));
        }
        bits_ += other.bits_;
    }

    std::size_t count_ones() const noexcept {
        std::size_t total = 0;
        for (std::size_t i = 0; i < words_.size(); ++i) {
            std::uint64_t w = words_[i];
            if (i + 1 == words_.size() && bits_ % 64 != 0) {
                w &= (std::uint64_t(1) << (bits_ % 64)) - 1;
            }
            while (w) { w &= (w - 1); ++total; }
        }
        return total;
    }

    std::string to_string() const {
        std::string s;
        s.reserve(bits_);
        for (std::size_t i = 0; i < bits_; ++i) s.push_back(test(i) ? '1' : '0');
        return s;
    }
};

} // namespace mystl

#endif
