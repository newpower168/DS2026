#ifndef MYSTL_LEFTIST_HEAP_H
#define MYSTL_LEFTIST_HEAP_H

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {

// 左式堆（可并优先队列）：满足堆序性与左式性质，merge 为 O(log n)
template <typename T, typename Compare = std::less<T>>
class leftist_heap {
    struct Node {
        T data;
        Node* left = nullptr;
        Node* right = nullptr;
        int npl = 0; // 最短空路径长度
        explicit Node(const T& v) : data(v) {}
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

    static int npl(Node* p) { return p ? p->npl : -1; }

    Node* merge_nodes(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;
        if (comp_(a->data, b->data)) std::swap(a, b);
        a->right = merge_nodes(a->right, b);
        if (npl(a->left) < npl(a->right)) std::swap(a->left, a->right);
        a->npl = npl(a->right) + 1;
        return a;
    }

public:
    explicit leftist_heap(Compare comp = Compare()) : comp_(comp) {}
    leftist_heap(const leftist_heap&) = delete;
    leftist_heap& operator=(const leftist_heap&) = delete;

    leftist_heap(leftist_heap&& other) noexcept
        : root_(other.root_), size_(other.size_), comp_(other.comp_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    leftist_heap& operator=(leftist_heap&& other) noexcept {
        if (this != &other) {
            destroy(root_);
            root_ = other.root_;
            size_ = other.size_;
            comp_ = other.comp_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~leftist_heap() { destroy(root_); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }

    const T& top() const {
        if (!root_) throw std::out_of_range("mystl::leftist_heap::top");
        return root_->data;
    }

    void push(const T& value) {
        root_ = merge_nodes(root_, new Node(value));
        ++size_;
    }

    void pop() {
        if (!root_) throw std::out_of_range("mystl::leftist_heap::pop");
        Node* l = root_->left;
        Node* r = root_->right;
        delete root_;
        root_ = merge_nodes(l, r);
        --size_;
    }

    // 合并另一堆后清空对方（破坏性合并）
    void merge(leftist_heap&& other) {
        root_ = merge_nodes(root_, other.root_);
        size_ += other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
    }
};

} // namespace mystl

#endif
