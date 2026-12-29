#ifndef MYSTL_SORT_H
#define MYSTL_SORT_H

#include "vector.h"
#include <chrono>
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 统一统计口径：
// comparisons = 元素间的比较次数；
// moves       = 记录写入/搬移次数（一次赋值计 1，一次 swap 计 3）；
// elapsed_ms  = 仅排序过程的墙钟时间（毫秒）。
struct SortStats {
    long long comparisons = 0;
    long long moves = 0;
    double elapsed_ms = 0.0;
};

template <typename T, typename Compare>
void insertion_sort(vector<T>& a, Compare comp, SortStats& st) {
    const std::size_t n = a.size();
    for (std::size_t i = 1; i < n; ++i) {
        T key = std::move(a[i]);
        st.moves += 1; // 取出 key
        std::size_t j = i;
        while (j > 0) {
            st.comparisons += 1;
            if (!comp(key, a[j - 1])) break;
            a[j] = std::move(a[j - 1]);
            st.moves += 1; // 后移一位
            --j;
        }
        a[j] = std::move(key);
        st.moves += 1; // 归位
    }
}

template <typename T>
void insertion_sort(vector<T>& a, SortStats& st) {
    insertion_sort(a, std::less<T>(), st);
}

// 希尔排序：2^k - 1 增量序列（7, 3, 1, ...）
template <typename T, typename Compare>
void shell_sort(vector<T>& a, Compare comp, SortStats& st) {
    const std::size_t n = a.size();
    int gap = 1;
    while (static_cast<std::size_t>(gap) * 2 + 1 < n) gap = gap * 2 + 1;
    for (; gap >= 1; gap = (gap - 1) / 2) {
        for (int i = gap; i < static_cast<int>(n); ++i) {
            T key = std::move(a[i]);
            st.moves += 1;
            int j = i;
            while (j >= gap) {
                st.comparisons += 1;
                if (!comp(key, a[j - gap])) break;
                a[j] = std::move(a[j - gap]);
                st.moves += 1;
                j -= gap;
            }
            a[j] = std::move(key);
            st.moves += 1;
        }
    }
}

template <typename T>
void shell_sort(vector<T>& a, SortStats& st) {
    shell_sort(a, std::less<T>(), st);
}

namespace detail {

template <typename T, typename Compare>
void insertion_sort_range(vector<T>& a, std::size_t lo, std::size_t hi,
                          Compare comp, SortStats& st);

template <typename T>
inline void swap_records(T& x, T& y, long long& moves) {
    T tmp = std::move(x);
    x = std::move(y);
    y = std::move(tmp);
    moves += 3;
}

template <typename T, typename Compare>
void sift_down(vector<T>& a, std::size_t start, std::size_t end, Compare comp, SortStats& st) {
    std::size_t root = start;
    while (true) {
        std::size_t child = root * 2 + 1;
        if (child > end) break;
        if (child + 1 <= end) {
            st.comparisons += 1;
            if (comp(a[child], a[child + 1])) ++child;
        }
        st.comparisons += 1;
        if (!comp(a[root], a[child])) break;
        swap_records(a[root], a[child], st.moves);
        root = child;
    }
}

template <typename T, typename Compare>
std::size_t median_of_three(vector<T>& a, std::size_t lo, std::size_t hi,
                            Compare comp, SortStats& st) {
    const std::size_t mid = lo + (hi - lo) / 2;
    st.comparisons += 1;
    if (comp(a[mid], a[lo])) swap_records(a[mid], a[lo], st.moves);
    st.comparisons += 1;
    if (comp(a[hi], a[lo])) swap_records(a[hi], a[lo], st.moves);
    st.comparisons += 1;
    if (comp(a[hi], a[mid])) swap_records(a[hi], a[mid], st.moves);
    return mid;
}

template <typename T, typename Compare>
void quick_sort_range(vector<T>& a, std::size_t lo, std::size_t hi,
                      Compare comp, SortStats& st) {
    while (lo < hi) {
        // 小区间使用直接插入排序，减少递归与比较开销
        if (hi - lo <= 16) {
            insertion_sort_range(a, lo, hi, comp, st);
            return;
        }
        const std::size_t pivotIdx = median_of_three(a, lo, hi, comp, st);
        swap_records(a[pivotIdx], a[hi], st.moves);
        const T pivot = a[hi];
        st.moves += 1;
        // Lomuto 划分：保持 [lo, store) < pivot，[store, hi) >= pivot
        std::size_t store = lo;
        for (std::size_t k = lo; k < hi; ++k) {
            st.comparisons += 1;
            if (comp(a[k], pivot)) {
                swap_records(a[store], a[k], st.moves);
                ++store;
            }
        }
        swap_records(a[store], a[hi], st.moves);
        const std::size_t j = store;
        // 优先递归较小区间，较大区间循环处理，将栈深度限制在 O(log n)
        if (j - lo < hi - j) {
            if (j > lo) quick_sort_range(a, lo, j - 1, comp, st);
            lo = j + 1;
        } else {
            if (j + 1 < hi) quick_sort_range(a, j + 1, hi, comp, st);
            hi = j - 1;
        }
    }
}

template <typename T, typename Compare>
void insertion_sort_range(vector<T>& a, std::size_t lo, std::size_t hi,
                          Compare comp, SortStats& st) {
    for (std::size_t i = lo + 1; i <= hi; ++i) {
        T key = std::move(a[i]);
        st.moves += 1;
        std::size_t j = i;
        while (j > lo) {
            st.comparisons += 1;
            if (!comp(key, a[j - 1])) break;
            a[j] = std::move(a[j - 1]);
            st.moves += 1;
            --j;
        }
        a[j] = std::move(key);
        st.moves += 1;
    }
}

template <typename T, typename Compare>
void merge_pass(vector<T>& a, vector<T>& buf, std::size_t lo, std::size_t mid,
                std::size_t hi, Compare comp, SortStats& st) {
    std::size_t i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        st.comparisons += 1;
        if (!comp(a[j], a[i])) {
            buf[k++] = std::move(a[i++]);
        } else {
            buf[k++] = std::move(a[j++]);
        }
        st.moves += 1;
    }
    while (i <= mid) { buf[k++] = std::move(a[i++]); st.moves += 1; }
    while (j <= hi) { buf[k++] = std::move(a[j++]); st.moves += 1; }
    for (std::size_t t = lo; t <= hi; ++t) { a[t] = std::move(buf[t]); st.moves += 1; }
}

} // namespace detail

// 快速排序：三点中值取枢轴 + 尾递归消解
template <typename T, typename Compare>
void quick_sort(vector<T>& a, Compare comp, SortStats& st) {
    if (a.size() > 1) detail::quick_sort_range(a, 0, a.size() - 1, comp, st);
}

template <typename T>
void quick_sort(vector<T>& a, SortStats& st) {
    quick_sort(a, std::less<T>(), st);
}

// 归并排序：自底向上，单次申请 O(n) 辅助空间
template <typename T, typename Compare>
void merge_sort(vector<T>& a, Compare comp, SortStats& st) {
    const std::size_t n = a.size();
    if (n < 2) return;
    vector<T> buf(n);
    for (std::size_t width = 1; width < n; width *= 2) {
        for (std::size_t lo = 0; lo < n; lo += 2 * width) {
            std::size_t mid = lo + width - 1;
            if (mid >= n) mid = n - 1;
            std::size_t hi = lo + 2 * width - 1;
            if (hi >= n) hi = n - 1;
            if (mid < hi) detail::merge_pass(a, buf, lo, mid, hi, comp, st);
        }
    }
}

template <typename T>
void merge_sort(vector<T>& a, SortStats& st) {
    merge_sort(a, std::less<T>(), st);
}

// 堆排序：自编下沉调整建立大根堆并逐个Extract-Max
template <typename T, typename Compare>
void heap_sort(vector<T>& a, Compare comp, SortStats& st) {
    const std::size_t n = a.size();
    if (n < 2) return;
    for (std::size_t i = n / 2; i-- > 0;) detail::sift_down(a, i, n - 1, comp, st);
    for (std::size_t end = n - 1; end > 0; --end) {
        detail::swap_records(a[0], a[end], st.moves);
        detail::sift_down(a, 0, end - 1, comp, st);
    }
}

template <typename T>
void heap_sort(vector<T>& a, SortStats& st) {
    heap_sort(a, std::less<T>(), st);
}

// 通用计时包装：只统计排序本身，复制/读文件/校验在外部
template <typename Func>
SortStats timed_sort(Func fn) {
    SortStats st;
    auto t0 = std::chrono::steady_clock::now();
    fn(st);
    auto t1 = std::chrono::steady_clock::now();
    st.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return st;
}

} // namespace mystl

#endif
