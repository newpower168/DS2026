#ifndef MYSTL_HASH_TABLE_H
#define MYSTL_HASH_TABLE_H

#include "list.h"
#include "vector.h"
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 散列表字典：拉链法解决冲突，负载因子超过 0.75 时扩容重散列
template <typename K, typename V, typename Hash = std::hash<K>>
class hash_table {
    struct Pair { K key; V value; };
    vector<list<Pair>> buckets_;
    std::size_t size_ = 0;
    Hash hasher_;

    std::size_t bucket_of(const K& key, std::size_t cap) const {
        return hasher_(key) % cap;
    }

    void rehash(std::size_t newCap) {
        vector<list<Pair>> old;
        old.swap(buckets_);
        buckets_.resize(newCap);
        for (std::size_t i = 0; i < old.size(); ++i) {
            for (const auto& p : old[i]) {
                buckets_[bucket_of(p.key, newCap)].push_back(p);
            }
        }
    }

public:
    explicit hash_table(std::size_t initial = 16) : buckets_(initial == 0 ? 16 : initial) {}

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    bool insert(const K& key, const V& value) {
        if ((size_ + 1) * 4 > buckets_.size() * 3) rehash(buckets_.size() * 2);
        auto& b = buckets_[bucket_of(key, buckets_.size())];
        for (const auto& p : b) if (p.key == key) return false;
        b.push_back(Pair{key, value});
        ++size_;
        return true;
    }

    V* find(const K& key) {
        auto& b = buckets_[bucket_of(key, buckets_.size())];
        for (auto& p : b) if (p.key == key) return &p.value;
        return nullptr;
    }

    const V* find(const K& key) const {
        const auto& b = buckets_[bucket_of(key, buckets_.size())];
        for (const auto& p : b) if (p.key == key) return &p.value;
        return nullptr;
    }

    bool erase(const K& key) {
        auto& b = buckets_[bucket_of(key, buckets_.size())];
        for (auto it = b.begin(); it != b.end(); ++it) {
            if ((*it).key == key) {
                b.erase(it);
                --size_;
                return true;
            }
        }
        return false;
    }
};

} // namespace mystl

#endif
