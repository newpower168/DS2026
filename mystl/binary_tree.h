#ifndef MYSTL_BINARY_TREE_H
#define MYSTL_BINARY_TREE_H

#include "queue.h"
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

template <typename T>
struct BinaryTreeNode {
    T data;
    BinaryTreeNode* left = nullptr;
    BinaryTreeNode* right = nullptr;
    explicit BinaryTreeNode(const T& v) : data(v) {}
};

// 自编二叉树：支持合并两棵子树、四种遍历，供 Huffman 建树与码表生成使用
template <typename T>
class BinaryTree {
    BinaryTreeNode<T>* root_ = nullptr;
    std::size_t size_ = 0;

    static void destroy(BinaryTreeNode<T>* p) {
        if (!p) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
    }

    static void preorder(BinaryTreeNode<T>* p, const std::function<void(const BinaryTreeNode<T>*)>& visit) {
        if (!p) return;
        visit(p);
        preorder(p->left, visit);
        preorder(p->right, visit);
    }

    static void inorder(BinaryTreeNode<T>* p, const std::function<void(const BinaryTreeNode<T>*)>& visit) {
        if (!p) return;
        inorder(p->left, visit);
        visit(p);
        inorder(p->right, visit);
    }

    static void postorder(BinaryTreeNode<T>* p, const std::function<void(const BinaryTreeNode<T>*)>& visit) {
        if (!p) return;
        postorder(p->left, visit);
        postorder(p->right, visit);
        visit(p);
    }

public:
    BinaryTree() = default;
    explicit BinaryTree(const T& rootData) : root_(new BinaryTreeNode<T>(rootData)), size_(1) {}

    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    BinaryTree(BinaryTree&& other) noexcept : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    BinaryTree& operator=(BinaryTree&& other) noexcept {
        if (this != &other) {
            destroy(root_);
            root_ = other.root_;
            size_ = other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~BinaryTree() { destroy(root_); }

    BinaryTreeNode<T>* root() noexcept { return root_; }
    const BinaryTreeNode<T>* root() const noexcept { return root_; }
    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return root_ == nullptr; }

    // 合并两棵已有树为一棵新树，接管左右子树的所有权
    static BinaryTree merge(BinaryTree&& left, BinaryTree&& right, const T& rootData) {
        BinaryTree tree(rootData);
        tree.root_->left = left.root_;
        tree.root_->right = right.root_;
        tree.size_ = 1 + left.size_ + right.size_;
        left.root_ = nullptr;
        left.size_ = 0;
        right.root_ = nullptr;
        right.size_ = 0;
        return tree;
    }

    void traverse_preorder(const std::function<void(const BinaryTreeNode<T>*)>& visit) const { preorder(root_, visit); }
    void traverse_inorder(const std::function<void(const BinaryTreeNode<T>*)>& visit) const { inorder(root_, visit); }
    void traverse_postorder(const std::function<void(const BinaryTreeNode<T>*)>& visit) const { postorder(root_, visit); }

    void traverse_level(const std::function<void(const BinaryTreeNode<T>*)>& visit) const {
        if (!root_) return;
        queue<const BinaryTreeNode<T>*> q;
        q.enqueue(root_);
        while (!q.empty()) {
            const BinaryTreeNode<T>* p = q.front();
            q.dequeue();
            visit(p);
            if (p->left) q.enqueue(p->left);
            if (p->right) q.enqueue(p->right);
        }
    }
};

} // namespace mystl

#endif
