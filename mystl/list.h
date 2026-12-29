#ifndef MYSTL_LIST_H
#define MYSTL_LIST_H

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace mystl {

// 双向循环链表（哨兵头结点）
template <typename T>
class list {
    struct Node {
        T data;
        Node* prev;
        Node* next;
        explicit Node(const T& v, Node* p = nullptr, Node* n = nullptr)
            : data(v), prev(p), next(n) {}
    };

    Node* head_;
    std::size_t size_;

    void link_before(Node* pos, Node* node) {
        node->prev = pos->prev;
        node->next = pos;
        pos->prev->next = node;
        pos->prev = node;
        ++size_;
    }

    static void unlink(Node* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

public:
    class iterator {
        Node* p_;
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = T;
        explicit iterator(Node* p = nullptr) : p_(p) {}
        T& operator*() const { return p_->data; }
        T* operator->() const { return &p_->data; }
        iterator& operator++() { p_ = p_->next; return *this; }
        iterator operator++(int) { iterator t(*this); p_ = p_->next; return t; }
        iterator& operator--() { p_ = p_->prev; return *this; }
        iterator operator--(int) { iterator t(*this); p_ = p_->prev; return t; }
        bool operator==(const iterator& o) const { return p_ == o.p_; }
        bool operator!=(const iterator& o) const { return p_ != o.p_; }
        Node* node() const { return p_; }
    };

    class const_iterator {
        const Node* p_;
    public:
        explicit const_iterator(const Node* p = nullptr) : p_(p) {}
        const T& operator*() const { return p_->data; }
        const T* operator->() const { return &p_->data; }
        const_iterator& operator++() { p_ = p_->next; return *this; }
        const_iterator operator++(int) { const_iterator t(*this); p_ = p_->next; return t; }
        bool operator==(const const_iterator& o) const { return p_ == o.p_; }
        bool operator!=(const const_iterator& o) const { return p_ != o.p_; }
    };

    list() : head_(new Node(T())), size_(0) {
        head_->prev = head_->next = head_;
    }

    list(std::initializer_list<T> init) : list() {
        for (const auto& v : init) push_back(v);
    }

    list(const list& other) : list() {
        for (const auto& v : other) push_back(v);
    }

    list(list&& other) noexcept : head_(other.head_), size_(other.size_) {
        other.head_ = new Node(T());
        other.head_->prev = other.head_->next = other.head_;
        other.size_ = 0;
    }

    list& operator=(const list& other) {
        if (this != &other) { list tmp(other); swap(tmp); }
        return *this;
    }

    list& operator=(list&& other) noexcept {
        if (this != &other) {
            clear();
            delete head_;
            head_ = other.head_;
            size_ = other.size_;
            other.head_ = new Node(T());
            other.head_->prev = other.head_->next = other.head_;
            other.size_ = 0;
        }
        return *this;
    }

    ~list() {
        clear();
        delete head_;
    }

    void swap(list& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(size_, other.size_);
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    iterator begin() noexcept { return iterator(head_->next); }
    iterator end() noexcept { return iterator(head_); }
    const_iterator begin() const noexcept { return const_iterator(head_->next); }
    const_iterator end() const noexcept { return const_iterator(head_); }

    T& front() noexcept { return head_->next->data; }
    T& back() noexcept { return head_->prev->data; }
    const T& front() const noexcept { return head_->next->data; }
    const T& back() const noexcept { return head_->prev->data; }

    iterator insert(iterator pos, const T& value) {
        Node* n = new Node(value);
        link_before(pos.node(), n);
        return iterator(n);
    }

    iterator erase(iterator pos) {
        if (pos.node() == head_) throw std::out_of_range("mystl::list::erase");
        Node* n = pos.node();
        iterator next(n->next);
        unlink(n);
        delete n;
        --size_;
        return next;
    }

    void push_front(const T& value) { insert(begin(), value); }
    void push_back(const T& value) { insert(end(), value); }
    void pop_front() { erase(begin()); }
    void pop_back() { erase(iterator(head_->prev)); }
    void clear() noexcept {
        Node* cur = head_->next;
        while (cur != head_) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_->prev = head_->next = head_;
        size_ = 0;
    }
};

} // namespace mystl

#endif
