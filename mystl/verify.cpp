// mystl 自编数据结构统一验证入口
// 编译：c++ -std=c++17 -O2 -I. mystl/verify.cpp -o verify
#include "avl_tree.h"
#include "b_tree.h"
#include "binary_heap.h"
#include "binary_tree.h"
#include "bitmap.h"
#include "bst.h"
#include "graph.h"
#include "hash_table.h"
#include "leftist_heap.h"
#include "list.h"
#include "queue.h"
#include "rb_tree.h"
#include "skip_list.h"
#include "sort.h"
#include "splay_tree.h"
#include "stack.h"
#include "vector.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using namespace mystl;

    // 向量与四种排序
    {
        vector<int> v{9, 3, 7, 1, 8, 2, 5, 4, 6};
        assert(v.size() == 9 && v[0] == 9);
        v.push_back(0);
        v.insert(v.begin(), 10);
        assert(v.front() == 10 && v.back() == 0);
        v.erase(v.begin());
        v.pop_back();
        assert(v.size() == 9);
        SortStats st;
        shell_sort(v, st);
        for (int i = 0; i < 9; ++i) assert(v[i] == i + 1);
        assert(st.comparisons > 0 && st.moves > 0);
    }

    // 列表、栈、队列
    {
        list<int> l{1, 2, 3};
        l.push_front(0);
        l.push_back(4);
        assert(l.size() == 5 && l.front() == 0 && l.back() == 4);
        l.erase(++l.begin());
        assert(l.size() == 4);

        stack<int> s;
        s.push(10); s.push(20);
        assert(s.top() == 20);
        s.pop();
        assert(s.top() == 10 && s.size() == 1);

        queue<int> q;
        for (int i = 0; i < 20; ++i) q.enqueue(i);
        for (int i = 0; i < 10; ++i) { assert(q.front() == i); q.dequeue(); }
        for (int i = 20; i < 30; ++i) q.enqueue(i);
        for (int i = 10; i < 30; ++i) { assert(q.front() == i); q.dequeue(); }
        assert(q.empty());
    }

    // 位图
    {
        bitmap b;
        b.push_back(true); b.push_back(false); b.push_back(true);
        b.append(b);
        assert(b.size() == 6 && b.to_string() == "101101" && b.count_ones() == 4);
        b.set(4, false);
        assert(b.test(4) == false && b[5] == true);
    }

    // 二叉树
    {
        struct D { int v; };
        BinaryTree<D> left(D{2}), right(D{3});
        BinaryTree<D> tree = BinaryTree<D>::merge(std::move(left), std::move(right), D{1});
        assert(tree.size() == 3);
        int sum = 0;
        tree.traverse_preorder([&](const BinaryTreeNode<D>* p) { sum += p->data.v; });
        assert(sum == 6);
        int cnt = 0;
        tree.traverse_level([&](const BinaryTreeNode<D>* p) { (void)p; ++cnt; });
        assert(cnt == 3);
    }

    // 图：BFS 与 Dijkstra
    {
        AdjMatrixGraph<int> g(4);
        g.add_undirected(0, 1, 1);
        g.add_undirected(1, 2, 2);
        g.add_undirected(0, 2, 10);
        g.add_undirected(2, 3, 3);
        auto pb = g.bfs(0);
        assert(pb[2] == 0 && pb[3] == 2); // BFS 最少路段：0->2 直达 1 段
        vector<int> dist;
        vector<std::size_t> prev;
        g.dijkstra(0, dist, prev);
        assert(dist[2] == 3 && dist[3] == 6);
        g.remove_undirected(1, 2);
        g.dijkstra(0, dist, prev);
        assert(dist[2] == 10 && dist[3] == 13);
        g.add_undirected(1, 2, 2);
        assert(g.has_edge(1, 2));
    }

    // 完全二叉堆与左式堆
    {
        auto cmp = [](int a, int b) { return a > b; }; // 最小堆
        binary_heap<int, decltype(cmp)> h(cmp);
        for (int x : {7, 2, 9, 1, 5}) h.push(x);
        assert(h.top() == 1);
        h.pop();
        assert(h.top() == 2 && h.size() == 4);

        leftist_heap<int, decltype(cmp)> lh(cmp);
        leftist_heap<int, decltype(cmp)> lh2(cmp);
        for (int x : {7, 2, 9}) lh.push(x);
        for (int x : {1, 5}) lh2.push(x);
        lh.merge(std::move(lh2));
        assert(lh.top() == 1 && lh.size() == 5);
        lh.pop();
        assert(lh.top() == 2);
    }

    // 搜索树与字典
    {
        std::vector<int> keys{5, 2, 8, 1, 3, 7, 9, 4, 6, 0};

        bst<int, int> b;
        for (int k : keys) assert(b.insert(k, k * 10));
        assert(*b.find(7) == 70);
        assert(b.erase(2) && b.find(2) == nullptr);
        std::vector<int> in;
        b.traverse_inorder([&](const int& k, const int&) { in.push_back(k); });
        assert(in.size() == 9);

        avl_tree<int, int> avl;
        for (int k : keys) assert(avl.insert(k, k));
        assert(avl.is_balanced() && avl.erase(5) && avl.is_balanced());
        assert(*avl.find(9) == 9);

        splay_tree<int, int> sp;
        for (int k : keys) assert(sp.insert(k, k));
        assert(*sp.find(3) == 3 && sp.root()->key == 3);
        assert(sp.erase(3) && sp.find(3) == nullptr);

        rb_tree<int, int> rb;
        for (int k : keys) assert(rb.insert(k, k));
        assert(rb.is_valid() && *rb.find(4) == 4);

        b_tree<int, int> bt;
        for (int k : keys) assert(bt.insert(k, k));
        assert(*bt.find(6) == 6);
        int cnt = 0;
        bt.traverse_inorder([&](const int&, const int&) { ++cnt; });
        assert(cnt == 10);

        hash_table<int, std::string> ht;
        for (int k : keys) assert(ht.insert(k, std::to_string(k)));
        assert(ht.find(8) && *ht.find(8) == "8");
        assert(ht.erase(8) && ht.find(8) == nullptr);

        skip_list<int, std::string> sl;
        for (int k : keys) assert(sl.insert(k, std::to_string(k)));
        assert(sl.find(7) && *sl.find(7) == "7");
        assert(sl.erase(7) && sl.find(7) == nullptr);
    }

    std::cout << "mystl verify: all structures passed\n";
    return 0;
}
