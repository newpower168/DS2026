#ifndef MYSTL_AVL_TREE_H
#define MYSTL_AVL_TREE_H

#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// AVL 自平衡二叉搜索树：任一结点左右子树高度差不超过 1
template <typename K, typename V, typename Compare = std::less<K>>
class avl_tree {
    struct Node {
        K key;
        V value;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };

    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static int h(Node* p) { return p ? p->height : 0; }
    static void update(Node* p) { p->height = 1 + std::max(h(p->left), h(p->right)); }
    static int balance(Node* p) { return p ? h(p->left) - h(p->right) : 0; }

    static Node* rotate_right(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }

    static Node* rotate_left(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }

    static Node* rebalance(Node* p) {
        update(p);
        int bf = balance(p);
        if (bf > 1) {
            if (balance(p->left) < 0) p->left = rotate_left(p->left); // LR
            return rotate_right(p);                                    // LL
        }
        if (bf < -1) {
            if (balance(p->right) > 0) p->right = rotate_right(p->right); // RL
            return rotate_left(p);                                        // RR
        }
        return p;
    }

    static void destroy(Node* p) {
        if (!p) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
    }

    Node* insert_node(Node* p, const K& key, const V& value, bool& added) {
        if (!p) { added = true; ++size_; return new Node(key, value); }
        if (comp_(key, p->key)) p->left = insert_node(p->left, key, value, added);
        else if (comp_(p->key, key)) p->right = insert_node(p->right, key, value, added);
        else { p->value = value; return p; }
        return rebalance(p);
    }

    Node* min_node(Node* p) const { while (p->left) p = p->left; return p; }

    Node* erase_node(Node* p, const K& key, bool& removed) {
        if (!p) return nullptr;
        if (comp_(key, p->key)) p->left = erase_node(p->left, key, removed);
        else if (comp_(p->key, key)) p->right = erase_node(p->right, key, removed);
        else {
            removed = true;
            if (!p->left || !p->right) {
                Node* child = p->left ? p->left : p->right;
                delete p;
                return child;
            }
            Node* succ = min_node(p->right);
            p->key = succ->key;
            p->value = succ->value;
            p->right = erase_node(p->right, succ->key, removed);
        }
        return rebalance(p);
    }

    V* find_node(Node* p, const K& key) const {
        while (p) {
            if (comp_(key, p->key)) p = p->left;
            else if (comp_(p->key, key)) p = p->right;
            else return &p->value;
        }
        return nullptr;
    }

    static void inorder(Node* p, const std::function<void(const K&, const V&)>& visit) {
        if (!p) return;
        inorder(p->left, visit);
        visit(p->key, p->value);
        inorder(p->right, visit);
    }

    static bool check(Node* p) {
        if (!p) return true;
        if (std::abs(balance(p)) > 1) return false;
        if (p->height != 1 + std::max(h(p->left), h(p->right))) return false;
        return check(p->left) && check(p->right);
    }

public:
    explicit avl_tree(Compare comp = Compare()) : comp_(comp) {}
    avl_tree(const avl_tree&) = delete;
    avl_tree& operator=(const avl_tree&) = delete;
    ~avl_tree() { destroy(root_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    int height() const noexcept { return h(root_); }
    bool is_balanced() const { return check(root_); }

    bool insert(const K& key, const V& value) {
        bool added = false;
        root_ = insert_node(root_, key, value, added);
        return added;
    }

    bool erase(const K& key) {
        bool removed = false;
        root_ = erase_node(root_, key, removed);
        if (removed) --size_;
        return removed;
    }

    V* find(const K& key) const { return find_node(root_, key); }

    void traverse_inorder(const std::function<void(const K&, const V&)>& visit) const {
        inorder(root_, visit);
    }
};

} // namespace mystl

#endif
