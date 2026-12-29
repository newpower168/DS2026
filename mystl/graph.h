#ifndef MYSTL_GRAPH_H
#define MYSTL_GRAPH_H

#include "binary_heap.h"
#include "queue.h"
#include "vector.h"
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace mystl {

// 邻接矩阵无向图；INF 表示无边/已封闭道路
template <typename Weight = int>
class AdjMatrixGraph {
public:
    static constexpr Weight INF = std::numeric_limits<Weight>::max() / 4;

private:
    std::size_t n_ = 0;
    vector<Weight> mat_; // n * n 展平存储

    std::size_t idx(std::size_t u, std::size_t v) const { return u * n_ + v; }

public:
    AdjMatrixGraph() = default;
    explicit AdjMatrixGraph(std::size_t n) { init(n); }

    void init(std::size_t n) {
        n_ = n;
        mat_.resize(n * n, INF);
        for (std::size_t i = 0; i < n; ++i) mat_[idx(i, i)] = Weight(0);
    }

    std::size_t vertex_count() const noexcept { return n_; }
    bool valid(std::size_t u) const noexcept { return u < n_; }

    void add_undirected(std::size_t u, std::size_t v, Weight w) {
        if (!valid(u) || !valid(v)) throw std::out_of_range("mystl::AdjMatrixGraph::add_undirected");
        mat_[idx(u, v)] = mat_[idx(v, u)] = w;
    }

    void remove_undirected(std::size_t u, std::size_t v) {
        if (!valid(u) || !valid(v)) throw std::out_of_range("mystl::AdjMatrixGraph::remove_undirected");
        mat_[idx(u, v)] = mat_[idx(v, u)] = INF;
    }

    bool has_edge(std::size_t u, std::size_t v) const {
        if (!valid(u) || !valid(v)) return false;
        return u != v && mat_[idx(u, v)] != INF;
    }

    Weight weight(std::size_t u, std::size_t v) const {
        if (!valid(u) || !valid(v)) throw std::out_of_range("mystl::AdjMatrixGraph::weight");
        return mat_[idx(u, v)];
    }

    // BFS 最少路段查询；返回前驱数组（不可达为 n_）
    vector<std::size_t> bfs(std::size_t s) const {
        vector<std::size_t> prev(n_, n_);
        if (!valid(s)) return prev;
        vector<bool> visited(n_, false);
        queue<std::size_t> q;
        visited[s] = true;
        q.enqueue(s);
        while (!q.empty()) {
            std::size_t u = q.front();
            q.dequeue();
            for (std::size_t v = 0; v < n_; ++v) {
                if (!visited[v] && mat_[idx(u, v)] != INF) {
                    visited[v] = true;
                    prev[v] = u;
                    q.enqueue(v);
                }
            }
        }
        return prev;
    }

    // Dijkstra 最短距离（自编完全二叉堆优化），返回 dist 与 prev
    void dijkstra(std::size_t s, vector<Weight>& dist, vector<std::size_t>& prev) const {
        dist.assign(n_, INF);
        prev.assign(n_, n_);
        if (!valid(s)) return;
        struct Entry { Weight d; std::size_t v; };
        auto cmp = [](const Entry& a, const Entry& b) { return a.d > b.d; }; // 最小堆
        binary_heap<Entry, decltype(cmp)> pq(cmp);
        dist[s] = Weight(0);
        pq.push(Entry{Weight(0), s});
        while (!pq.empty()) {
            Entry cur = pq.extract();
            if (cur.d != dist[cur.v]) continue; // 过期条目
            for (std::size_t v = 0; v < n_; ++v) {
                Weight w = mat_[idx(cur.v, v)];
                if (v == cur.v || w == INF) continue;
                if (cur.d + w < dist[v]) {
                    dist[v] = cur.d + w;
                    prev[v] = cur.v;
                    pq.push(Entry{dist[v], v});
                }
            }
        }
    }
};

} // namespace mystl

#endif
