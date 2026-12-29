#ifndef MYSTL_RB_TREE_H
#define MYSTL_RB_TREE_H

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 红黑树：每个结点非红即黑，根黑、叶空(NIL)黑、红结点子女黑、各路径黑高相等
template <typename K, typename V, typename Compare = std::less<K>>
class rb_tree {
    struct Node {
        K key;
        V value;
        Node* parent = nullptr;
        Node* left = nullptr;
        Node* right = nullptr;
        bool red = true;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };

    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static bool is_red(Node* p) { return p && p->red; }
    static Node* grandparent(Node* n) { return n && n->parent ? n->parent->parent : nullptr; }
    static Node* uncle(Node* n) {
        Node* g = grandparent(n);
        if (!g) return nullptr;
        return n->parent == g->left ? g->right : g->left;
    }

    static void destroy(Node* p) {
        if (!p) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
    }

    void rotate_left(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left) y->left->parent = x;
        y->parent = x->parent;
        if (!x->parent) root_ = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rotate_right(Node* x) {
        Node* y = x->left;
        x->left = y->right;
        if (y->right) y->right->parent = x;
        y->parent = x->parent;
        if (!x->parent) root_ = y;
        else if (x == x->parent->right) x->parent->right = y;
        else x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    void insert_fixup(Node* n) {
        while (is_red(n->parent)) {
            Node* p = n->parent;
            Node* g = grandparent(n);
            if (!g) break;
            Node* u = uncle(n);
            if (is_red(u)) {
                p->red = false;
                u->red = false;
                g->red = true;
                n = g;
            } else {
                if (p == g->left) {
                    if (n == p->right) { n = p; rotate_left(n); p = n->parent; g = grandparent(n); }
                    p->red = false;
                    g->red = true;
                    rotate_right(g);
                } else {
                    if (n == p->left) { n = p; rotate_right(n); p = n->parent; g = grandparent(n); }
                    p->red = false;
                    g->red = true;
                    rotate_left(g);
                }
            }
        }
        root_->red = false;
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

    static int black_height(Node* p) {
        if (!p) return 1;
        int lh = black_height(p->left);
        int rh = black_height(p->right);
        if (lh != rh || (p->red && (is_red(p->left) || is_red(p->right)))) return -1;
        return lh + (p->red ? 0 : 1);
    }

public:
    explicit rb_tree(Compare comp = Compare()) : comp_(comp) {}
    rb_tree(const rb_tree&) = delete;
    rb_tree& operator=(const rb_tree&) = delete;
    ~rb_tree() { destroy(root_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    Node* root() noexcept { return root_; }
    bool is_valid() const { return !root_ || (!root_->red && black_height(root_) > 0); }

    bool insert(const K& key, const V& value) {
        Node* parent = nullptr;
        Node* cur = root_;
        while (cur) {
            parent = cur;
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else { cur->value = value; return false; }
        }
        Node* n = new Node(key, value);
        n->parent = parent;
        if (!parent) root_ = n;
        else if (comp_(key, parent->key)) parent->left = n;
        else parent->right = n;
        ++size_;
        insert_fixup(n);
        return true;
    }

    V* find(const K& key) const { return find_node(root_, key); }

    void traverse_inorder(const std::function<void(const K&, const V&)>& visit) const {
        inorder(root_, visit);
    }
};

} // namespace mystl

#endif
