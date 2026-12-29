#ifndef MYSTL_SPLAY_TREE_H
#define MYSTL_SPLAY_TREE_H

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 伸展树：每次访问将目标结点旋转至根，利用局部性获得均摊 O(log n)
template <typename K, typename V, typename Compare = std::less<K>>
class splay_tree {
    struct Node {
        K key;
        V value;
        Node* parent = nullptr;
        Node* left = nullptr;
        Node* right = nullptr;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };

    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static void destroy(Node* p) {
        if (!p) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
    }

    void rotate(Node* x) {
        Node* p = x->parent;
        Node* g = p->parent;
        if (p->left == x) {
            p->left = x->right;
            if (x->right) x->right->parent = p;
            x->right = p;
        } else {
            p->right = x->left;
            if (x->left) x->left->parent = p;
            x->left = p;
        }
        p->parent = x;
        x->parent = g;
        if (!g) root_ = x;
        else if (g->left == p) g->left = x;
        else g->right = x;
    }

    void splay(Node* x) {
        while (x->parent) {
            Node* p = x->parent;
            Node* g = p->parent;
            if (!g) {
                rotate(x);
            } else if ((p->left == x) == (g->left == p)) {
                rotate(p);
                rotate(x);
            } else {
                rotate(x);
                rotate(x);
            }
        }
    }

    Node* find_node(const K& key) {
        Node* cur = root_;
        while (cur) {
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else break;
        }
        if (cur) splay(cur);
        return cur;
    }

    static void inorder(Node* p, const std::function<void(const K&, const V&)>& visit) {
        if (!p) return;
        inorder(p->left, visit);
        visit(p->key, p->value);
        inorder(p->right, visit);
    }

public:
    explicit splay_tree(Compare comp = Compare()) : comp_(comp) {}
    splay_tree(const splay_tree&) = delete;
    splay_tree& operator=(const splay_tree&) = delete;
    ~splay_tree() { destroy(root_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    Node* root() noexcept { return root_; }

    bool insert(const K& key, const V& value) {
        if (!root_) { root_ = new Node(key, value); ++size_; return true; }
        Node* cur = root_;
        Node* parent = nullptr;
        while (cur) {
            parent = cur;
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else { splay(cur); cur->value = value; return false; }
        }
        Node* n = new Node(key, value);
        n->parent = parent;
        if (comp_(key, parent->key)) parent->left = n;
        else parent->right = n;
        ++size_;
        splay(n);
        return true;
    }

    V* find(const K& key) {
        Node* n = find_node(key);
        return n ? &n->value : nullptr;
    }

    bool erase(const K& key) {
        Node* n = find_node(key);
        if (!n) return false;
        splay(n);
        Node* left = n->left;
        Node* right = n->right;
        if (left) left->parent = nullptr;
        if (right) right->parent = nullptr;
        delete n;
        --size_;
        if (!left) { root_ = right; return true; }
        // 将左子树最大结点伸展为根，再接上右子树
        Node* maxLeft = left;
        while (maxLeft->right) maxLeft = maxLeft->right;
        splay(maxLeft);
        root_->right = right;
        if (right) right->parent = root_;
        return true;
    }

    void traverse_inorder(const std::function<void(const K&, const V&)>& visit) const {
        inorder(root_, visit);
    }
};

} // namespace mystl

#endif
