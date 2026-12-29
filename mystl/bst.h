#ifndef MYSTL_BST_H
#define MYSTL_BST_H

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 二叉搜索树字典：左子树键 < 根键 < 右子树键
template <typename K, typename V, typename Compare = std::less<K>>
class bst {
    struct Node {
        K key;
        V value;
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

    V* find_node(Node* p, const K& key) {
        while (p) {
            if (comp_(key, p->key)) p = p->left;
            else if (comp_(p->key, key)) p = p->right;
            else return &p->value;
        }
        return nullptr;
    }

    bool insert_node(Node*& p, const K& key, const V& value) {
        if (!p) { p = new Node(key, value); ++size_; return true; }
        if (comp_(key, p->key)) return insert_node(p->left, key, value);
        if (comp_(p->key, key)) return insert_node(p->right, key, value);
        p->value = value;
        return false;
    }

    static void transplant(Node*& parentLink, Node* u, Node* v) {
        if (!u->left) parentLink = v;
        else u->left->right = v;
    }

    // 返回删除后的子树根
    Node* erase_node(Node* p, const K& key, bool& removed) {
        if (!p) return nullptr;
        if (comp_(key, p->key)) p->left = erase_node(p->left, key, removed);
        else if (comp_(p->key, key)) p->right = erase_node(p->right, key, removed);
        else {
            removed = true;
            if (!p->left) { Node* r = p->right; delete p; return r; }
            if (!p->right) { Node* l = p->left; delete p; return l; }
            Node* succ = p->right;
            while (succ->left) succ = succ->left;
            p->key = succ->key;
            p->value = succ->value;
            p->right = erase_node(p->right, succ->key, removed);
        }
        return p;
    }

    static void inorder(Node* p, const std::function<void(const K&, const V&)>& visit) {
        if (!p) return;
        inorder(p->left, visit);
        visit(p->key, p->value);
        inorder(p->right, visit);
    }

public:
    explicit bst(Compare comp = Compare()) : comp_(comp) {}
    bst(const bst&) = delete;
    bst& operator=(const bst&) = delete;
    ~bst() { destroy(root_); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    Node* root() noexcept { return root_; }

    bool insert(const K& key, const V& value) { return insert_node(root_, key, value); }
    V* find(const K& key) { return find_node(root_, key); }
    const V* find(const K& key) const { return const_cast<bst*>(this)->find_node(root_, key); }

    bool erase(const K& key) {
        bool removed = false;
        root_ = erase_node(root_, key, removed);
        if (removed) --size_;
        return removed;
    }

    void traverse_inorder(const std::function<void(const K&, const V&)>& visit) const {
        inorder(root_, visit);
    }
};

} // namespace mystl

#endif
