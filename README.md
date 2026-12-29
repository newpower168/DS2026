# DS2026 算法与数据结构课程实验

C++17 实现的四个课程实验及自编数据结构库 `mystl/`。所有程序从仓库根目录运行；示例数据按数据包目录解压后合并到本地 `exp/expN/data/`，**数据文件、IDE 工程和编译产物均不纳入 Git**。

## 编译环境

- 语言标准：C++17（g++ 11+ / Clang 15+ / MSVC 19.3+ 均可，无第三方依赖）
- 推荐编译选项：`-std=c++17 -O2`（开启优化以便百万条基准在合理时间内完成）
- 字符编码：源文件与数据文件统一 UTF-8

在仓库根目录构建（Linux / macOS / Git Bash）：

```bash
c++ -std=c++17 -O2 -I. mystl/verify.cpp    -o verify
c++ -std=c++17 -O2 -I. exp/exp1/main.cpp   -o exp1
c++ -std=c++17 -O2 -I. exp/exp2/main.cpp   -o exp2
c++ -std=c++17 -O2 -I. exp/exp3/main.cpp   -o exp3
c++ -std=c++17 -O2 -I. exp/exp4/main.cpp   -o exp4
```

Windows PowerShell 将 `-o name` 换为 `-o name.exe`，运行用 `.\name.exe`。可执行文件与中间文件请留在本地。

## 四个演示入口与数据路径

| 实验 | 入口 | 本地数据路径 | 说明 |
| --- | --- | --- | --- |
| exp1 表达式计算器 | `./exp1` | `exp/exp1/data/expressions.txt` | 无参且 stdin 为终端时自动演示数据文件并进入交互；管道输入逐行输出结果或错误；`./exp1 <文件>` 逐行输出 |
| exp2 Huffman 编解码 | `./exp2` | `exp/exp2/data/tiny_aaabbc.txt`、`training_letters.txt`、`avalon_frequencies.txt` | 无参依次演示 aaabbc、正文频数、演讲码表、单字母与异常；`./exp2 <语料> [文本或文本文件]`；`./exp2 --freq <频数文件> [文本]` |
| exp3 校园导航 | `./exp3` | `exp/exp3/data/campus_map.txt`、`campus_map_unreachable.txt` | 无参演示 BFS、Dijkstra、经停、封路/恢复与不可达；`./exp3 <地图> [查询文件]`，命令为 `bfs/distance/close/open` |
| exp4 计量记录排序 | `./exp4` | `exp/exp4/data/readings_demo.txt`、`benchmark/`、`external/` | 无参演示希尔逐趟、九份基准、插入对比与 100 万外部排序；`./exp4 --export <输入> <输出>`；`./exp4 --external <输入> [输出]`；`./exp4 --external-all` |

常用自定义命令示例：

```bash
./exp1 exp/exp1/data/expressions.txt
./exp2 --freq exp/exp2/data/avalon_frequencies.txt "Dream!"
./exp3 exp/exp3/data/campus_map.txt
./exp4 --export exp/exp4/data/readings_demo.txt exp/exp4/data/sorted_demo.txt
./exp4 --external exp/exp4/data/external/arrival_1000000.txt
```

各实验报告见 `exp/exp1/report.pdf` ～ `exp/exp4/report.pdf`。排序结果、外部排序临时分段和运行日志留在本地，不提交。

## mystl 自编数据结构库

四个应用只调用 `mystl/` 中的容器与算法；标准库仅用于字符串、文件读写、计时和结果核对。

| 章节 | 结构 | 头文件 | 主要接口 / 复杂度 |
| --- | --- | --- | --- |
| 向量 | 动态数组 | `mystl/vector.h` | 随机访问 O(1)，尾插均摊 O(1) |
| 向量算法 | 插入/希尔/快速/归并/堆排序 | `mystl/sort.h` | 统一比较次数、搬移次数与计时统计；希尔增量 2^k−1 |
| 列表 | 双向循环链表 | `mystl/list.h` | 哨兵头结点，任意位置插删 O(1) |
| 栈 | 向量适配器 | `mystl/stack.h` | push/pop/top O(1)，供 exp1 使用 |
| 队列 | 循环数组 | `mystl/queue.h` | enqueue/dequeue 均摊 O(1)，供 exp3 BFS 使用 |
| 位图 | 64 位字块位串 | `mystl/bitmap.h` | set/test/append/count，记录有效位数，供 exp2 使用 |
| 二叉树 | 结点、合并与四种遍历 | `mystl/binary_tree.h` | merge/preorder/inorder/postorder/level，供 exp2 Huffman 树使用 |
| 图 | 邻接矩阵 | `mystl/graph.h` | 无向边增删、BFS、堆优化 Dijkstra，供 exp3 使用 |
| 搜索树 | BST | `mystl/bst.h` | 插入、查找、删除，平均 O(log n) |
| 搜索树 | AVL 树 | `mystl/avl_tree.h` | LL/LR/RR/RL 旋转与平衡校验 |
| 搜索树 | 伸展树 | `mystl/splay_tree.h` | splay 旋转，均摊 O(log n) |
| 搜索树 | 红黑树 | `mystl/rb_tree.h` | 插入修复与黑高校验 |
| 搜索树 | B 树 | `mystl/b_tree.h` | 最小度 t，结点分裂与中序遍历 |
| 字典 | 散列表 | `mystl/hash_table.h` | 拉链法、负载因子扩容重散列 |
| 字典 | 跳表 | `mystl/skip_list.h` | 多层有序链表，期望 O(log n) |
| 优先级队列 | 完全二叉堆 | `mystl/binary_heap.h` | push/pop/top O(log n)，供 exp2、exp3、exp4 外排使用 |
| 优先级队列 | 左式堆 | `mystl/leftist_heap.h` | 基于 npl 的可并堆，merge O(log n) |

验证入口：`mystl/verify.cpp`（编译命令见上），运行后依次自测上述全部结构并输出 `mystl verify: all structures passed`。
