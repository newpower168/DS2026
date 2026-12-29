#ifndef MYSTL_SKIP_LIST_H
#define MYSTL_SKIP_LIST_H

#include <cstddef>
#include <cstdlib>
#include <functional>
#include <utility>

namespace mystl {

// 跳表字典：多层有序前向链表，期望插入/查找/删除 O(log n)
template <typename K, typename V, typename Compare = std::less<K>>
class skip_list {
    static constexpr int MAX_LEVEL = 16;

    struct Node {
        K key;
        V value;
        int level;
        Node* next[MAX_LEVEL];
        Node(const K& k, const V& v, int lv) : key(k), value(v), level(lv) {
            for (int i = 0; i < MAX_LEVEL; ++i) next[i] = nullptr;
        }
    };

    Node* head_;
    int level_ = 1;
    std::size_t size_ = 0;
    Compare comp_;

    int random_level() const {
        int lv = 1;
        while (lv < MAX_LEVEL && (std::rand() & 1)) ++lv;
        return lv;
    }

    void destroy(Node* p) {
        while (p) { Node* n = p->next[0]; delete p; p = n; }
    }

public:
    explicit skip_list(Compare comp = Compare())
        : head_(new Node(K(), V(), MAX_LEVEL)), comp_(comp) {}
    skip_list(const skip_list&) = delete;
    skip_list& operator=(const skip_list&) = delete;
    ~skip_list() { destroy(head_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    int levels() const noexcept { return level_; }

    bool insert(const K& key, const V& value) {
        Node* update[MAX_LEVEL];
        Node* cur = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
            update[i] = cur;
        }
        cur = cur->next[0];
        if (cur && !comp_(key, cur->key) && !comp_(cur->key, key)) return false;
        int lv = random_level();
        if (lv > level_) {
            for (int i = level_; i < lv; ++i) update[i] = head_;
            level_ = lv;
        }
        Node* n = new Node(key, value, lv);
        for (int i = 0; i < lv; ++i) {
            n->next[i] = update[i]->next[i];
            update[i]->next[i] = n;
        }
        ++size_;
        return true;
    }

    V* find(const K& key) {
        Node* cur = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
        }
        cur = cur->next[0];
        if (cur && !comp_(key, cur->key) && !comp_(cur->key, key)) return &cur->value;
        return nullptr;
    }

    bool erase(const K& key) {
        Node* update[MAX_LEVEL];
        Node* cur = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
            update[i] = cur;
        }
        cur = cur->next[0];
        if (!cur || comp_(key, cur->key) || comp_(cur->key, key)) return false;
        for (int i = 0; i < level_; ++i) {
            if (update[i]->next[i] == cur) update[i]->next[i] = cur->next[i];
        }
        delete cur;
        while (level_ > 1 && head_->next[level_ - 1] == nullptr) --level_;
        --size_;
        return true;
    }
};

} // namespace mystl

#endif
