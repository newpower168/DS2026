#ifndef MYSTL_B_TREE_H
#define MYSTL_B_TREE_H

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// B 树（最小度 t）：除根外每个非根结点至少有 t-1 个关键字，最多 2t-1 个关键字
template <typename K, typename V, typename Compare = std::less<K>, int t = 2>
class b_tree {
    struct Entry { K key; V value; };
    struct Node {
        bool leaf = true;
        int count = 0;
        Node* child[2 * t] = {};   // 最多 2t-1 个关键字对应 2t 个孩子
        Entry entry[2 * t - 1];
    };

    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static void destroy(Node* p) {
        if (!p) return;
        for (int i = 0; i <= p->count; ++i) destroy(p->child[i]);
        delete p;
    }

    V* find_node(Node* p, const K& key) const {
        int i = 0;
        while (i < p->count && comp_(p->entry[i].key, key)) ++i;
        if (i < p->count && !comp_(key, p->entry[i].key)) return &p->entry[i].value;
        if (p->leaf) return nullptr;
        return find_node(p->child[i], key);
    }

    void split_child(Node* parent, int i) {
        Node* y = parent->child[i];
        Node* z = new Node();
        z->leaf = y->leaf;
        z->count = t - 1;
        for (int j = 0; j < t - 1; ++j) z->entry[j] = y->entry[j + t];
        if (!y->leaf) {
            for (int j = 0; j < t; ++j) {
                z->child[j] = y->child[j + t];
                y->child[j + t] = nullptr;
            }
        }
        y->count = t - 1;
        for (int j = parent->count; j > i; --j) {
            parent->entry[j] = parent->entry[j - 1];
            parent->child[j + 1] = parent->child[j];
        }
        parent->entry[i] = y->entry[t - 1];
        parent->child[i + 1] = z;
        ++parent->count;
    }

    bool insert_nonfull(Node* p, const K& key, const V& value) {
        int i = p->count - 1;
        if (p->leaf) {
            while (i >= 0 && comp_(key, p->entry[i].key)) {
                p->entry[i + 1] = p->entry[i];
                --i;
            }
            if (i >= 0 && !comp_(key, p->entry[i].key) && !comp_(p->entry[i].key, key)) {
                p->entry[i].value = value;
                return false;
            }
            p->entry[i + 1] = Entry{key, value};
            ++p->count;
            ++size_;
            return true;
        }
        while (i >= 0 && comp_(key, p->entry[i].key)) --i;
        ++i;
        if (p->child[i]->count == 2 * t - 1) {
            split_child(p, i);
            if (!comp_(key, p->entry[i].key) && !comp_(p->entry[i].key, key)) {
                p->entry[i].value = value;
                return false; // 键已存在
            }
            if (!comp_(key, p->entry[i].key)) ++i; // key > 提升关键字，进入右子树
        }
        return insert_nonfull(p->child[i], key, value);
    }

    static void inorder(Node* p, const std::function<void(const K&, const V&)>& visit) {
        if (!p) return;
        for (int i = 0; i < p->count; ++i) {
            if (!p->leaf) inorder(p->child[i], visit);
            visit(p->entry[i].key, p->entry[i].value);
        }
        if (!p->leaf) inorder(p->child[p->count], visit);
    }

public:
    explicit b_tree(Compare comp = Compare()) : comp_(comp) {}
    b_tree(const b_tree&) = delete;
    b_tree& operator=(const b_tree&) = delete;
    ~b_tree() { destroy(root_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    int degree() const noexcept { return t; }

    bool insert(const K& key, const V& value) {
        if (!root_) {
            root_ = new Node();
            root_->entry[0] = Entry{key, value};
            root_->count = 1;
            ++size_;
            return true;
        }
        if (root_->count == 2 * t - 1) {
            Node* s = new Node();
            s->leaf = false;
            s->child[0] = root_;
            root_ = s;
            split_child(root_, 0);
        }
        return insert_nonfull(root_, key, value);
    }

    V* find(const K& key) const { return root_ ? find_node(root_, key) : nullptr; }

    void traverse_inorder(const std::function<void(const K&, const V&)>& visit) const {
        inorder(root_, visit);
    }
};

} // namespace mystl

#endif
