// 实验三：中国计量大学校园导航（自编邻接矩阵 + 队列 BFS + 堆优化 Dijkstra）
// 编译：c++ -std=c++17 -O2 exp/exp3/main.cpp -o exp3
#include "../../mystl/graph.h"
#include "../../mystl/queue.h"
#include "../../mystl/vector.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <io.h>
#define STDIN_IS_TTY (_isatty(_fileno(stdin)) != 0)
#else
#include <unistd.h>
#define STDIN_IS_TTY (isatty(0) != 0)
#endif

namespace {

struct Edge { int u, v, w; };

struct CampusMap {
    mystl::vector<std::string> ids;
    mystl::vector<std::string> names;
    mystl::vector<Edge> edges;
    mystl::AdjMatrixGraph<int> graph;

    int lookup(const std::string& id) const {
        for (std::size_t i = 0; i < ids.size(); ++i) {
            if (ids[i] == id) return static_cast<int>(i);
        }
        return -1;
    }
};

bool load_map(const std::string& path, CampusMap& m) {
    std::ifstream fin(path);
    if (!fin) return false;
    int n = 0, roadCount = 0;
    if (!(fin >> n >> roadCount)) return false;
    m.ids.clear(); m.names.clear(); m.edges.clear();
    m.graph.init(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        std::string id, name;
        if (!(fin >> id >> name)) return false;
        m.ids.push_back(id);
        m.names.push_back(name);
    }
    for (int i = 0; i < roadCount; ++i) {
        std::string a, b;
        int w = 0;
        if (!(fin >> a >> b >> w)) return false;
        int u = m.lookup(a), v = m.lookup(b);
        if (u < 0 || v < 0) return false;
        m.edges.push_back(Edge{u, v, w});
        m.graph.add_undirected(static_cast<std::size_t>(u), static_cast<std::size_t>(v), w);
    }
    return true;
}

mystl::vector<std::size_t> restore_path(const mystl::vector<std::size_t>& prev,
                                        std::size_t s, std::size_t t) {
    mystl::vector<std::size_t> rev;
    if (s == t) { rev.push_back(s); return rev; }
    std::size_t cur = t;
    const std::size_t nil = prev.size();
    while (cur != s && cur != nil) {
        rev.push_back(cur);
        cur = prev[cur];
    }
    if (cur != s) return mystl::vector<std::size_t>(); // 不可达
    rev.push_back(s);
    mystl::vector<std::size_t> path;
    for (std::size_t i = rev.size(); i-- > 0;) path.push_back(rev[i]);
    return path;
}

void print_path(const CampusMap& m, const mystl::vector<std::size_t>& path) {
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (i) std::cout << " → ";
        std::cout << m.ids[path[i]] << " " << m.names[path[i]];
    }
    long long dist = 0;
    for (std::size_t i = 1; i < path.size(); ++i) {
        int w = m.graph.weight(path[i - 1], path[i]);
        dist += w;
    }
    std::cout << "\n" << (path.size() - 1) << " 段、" << dist << " 米\n";
}

void query_bfs(const CampusMap& m, const std::string& s, const std::string& t) {
    int u = m.lookup(s), v = m.lookup(t);
    if (u < 0 || v < 0) {
        std::cout << "错误：无效地点编号 " << (u < 0 ? s : t) << "\n";
        return;
    }
    mystl::vector<std::size_t> prev = m.graph.bfs(static_cast<std::size_t>(u));
    mystl::vector<std::size_t> path = restore_path(prev, static_cast<std::size_t>(u), static_cast<std::size_t>(v));
    if (path.empty()) { std::cout << "错误：终点不可达\n"; return; }
    print_path(m, path);
}

void query_distance(const CampusMap& m, const std::string& s, const std::string& t,
                    const std::string& via) {
    int u = m.lookup(s), v = m.lookup(t);
    if (u < 0 || v < 0) {
        std::cout << "错误：无效地点编号 " << (u < 0 ? s : t) << "\n";
        return;
    }
    int w = -1;
    if (!via.empty()) {
        w = m.lookup(via);
        if (w < 0) { std::cout << "错误：无效地点编号 " << via << "\n"; return; }
    }
    mystl::vector<int> dist;
    mystl::vector<std::size_t> prev;
    m.graph.dijkstra(static_cast<std::size_t>(u), dist, prev);
    mystl::vector<std::size_t> path = restore_path(prev, static_cast<std::size_t>(u), static_cast<std::size_t>(v));
    if (w >= 0) {
        mystl::vector<int> dist2;
        mystl::vector<std::size_t> prev2;
        m.graph.dijkstra(static_cast<std::size_t>(w), dist2, prev2);
        mystl::vector<std::size_t> p1 = restore_path(prev, static_cast<std::size_t>(u), static_cast<std::size_t>(w));
        mystl::vector<std::size_t> p2 = restore_path(prev2, static_cast<std::size_t>(w), static_cast<std::size_t>(v));
        if (p1.empty() || p2.empty()) { std::cout << "错误：终点不可达\n"; return; }
        path = p1;
        for (std::size_t i = 1; i < p2.size(); ++i) path.push_back(p2[i]);
    }
    if (path.empty()) { std::cout << "错误：终点不可达\n"; return; }
    print_path(m, path);
}

void query_close_open(CampusMap& m, const std::string& cmd, const std::string& a, const std::string& b) {
    int u = m.lookup(a), v = m.lookup(b);
    if (u < 0 || v < 0) {
        std::cout << "错误：无效地点编号 " << (u < 0 ? a : b) << "\n";
        return;
    }
    if (cmd == "close") {
        m.graph.remove_undirected(static_cast<std::size_t>(u), static_cast<std::size_t>(v));
        std::cout << "已封闭双向道路 " << a << " — " << b << "\n";
    } else {
        int w = -1;
        for (std::size_t i = 0; i < m.edges.size(); ++i) {
            const Edge& e = m.edges[i];
            if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) { w = e.w; break; }
        }
        if (w < 0) { std::cout << "错误：" << a << " — " << b << " 不是地图中的道路\n"; return; }
        m.graph.add_undirected(static_cast<std::size_t>(u), static_cast<std::size_t>(v), w);
        std::cout << "已恢复双向道路 " << a << " — " << b << "\n";
    }
}

void execute(CampusMap& m, const std::string& line, bool showCommand) {
    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) return;
    if (showCommand) std::cout << "\n> " << line << "\n";
    if (cmd == "bfs" || cmd == "distance") {
        std::string s, t, via;
        if (!(iss >> s >> t)) { std::cout << "错误：缺少起点或终点\n"; return; }
        iss >> via;
        if (cmd == "bfs") {
            if (!via.empty()) std::cout << "提示：bfs 模式忽略经停点\n";
            query_bfs(m, s, t);
        } else {
            query_distance(m, s, t, via);
        }
    } else if (cmd == "close" || cmd == "open") {
        std::string a, b;
        if (!(iss >> a >> b)) { std::cout << "错误：缺少道路两端编号\n"; return; }
        query_close_open(m, cmd, a, b);
    } else if (cmd == "quit" || cmd == "exit") {
        // 由调用方处理
    } else {
        std::cout << "错误：未知命令 " << cmd << "\n";
    }
}

void run_demo() {
    CampusMap m;
    if (!load_map("exp/exp3/data/campus_map.txt", m)) {
        std::cerr << "无法打开主地图 exp/exp3/data/campus_map.txt\n";
        return;
    }
    std::cout << "主地图已加载：" << m.ids.size() << " 个地点，" << m.edges.size() << " 条双向道路\n";
    const char* cmds[] = {
        "bfs 01 08",
        "distance 01 08",
        "distance 01 08 02",
        "close 09 30",
        "distance 01 08",
        "distance 08 01",
        "open 09 30",
        "distance 01 08",
        "distance 02 02",
        "distance 01 99",
        "distance 99 01"
    };
    for (const char* c : cmds) execute(m, c, true);

    CampusMap unreachable;
    if (load_map("exp/exp3/data/campus_map_unreachable.txt", unreachable)) {
        std::cout << "\n== 测试地图：不可达验证 ==\n";
        execute(unreachable, "distance 01 15", true);
        execute(unreachable, "bfs 01 15", true);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc == 1) {
        run_demo();
        if (STDIN_IS_TTY) {
            CampusMap m;
            if (!load_map("exp/exp3/data/campus_map.txt", m)) return 0;
            std::cout << "\n== 交互模式（bfs/distance/close/open，quit 退出）==\n";
            std::string line;
            while (true) {
                std::cout << "> " << std::flush;
                if (!std::getline(std::cin, line)) break;
                if (line == "quit" || line == "exit") break;
                execute(m, line, false);
            }
        }
        return 0;
    }

    CampusMap m;
    if (!load_map(argv[1], m)) {
        std::cerr << "无法打开地图文件: " << argv[1] << "\n";
        return 1;
    }
    if (argc > 2) {
        std::ifstream qf(argv[2]);
        if (!qf) { std::cerr << "无法打开查询文件: " << argv[2] << "\n"; return 1; }
        std::string line;
        while (std::getline(qf, line)) execute(m, line, true);
    } else {
        std::string line;
        bool interactive = STDIN_IS_TTY;
        if (interactive) std::cout << "输入查询命令（bfs/distance/close/open），quit 退出\n";
        while (true) {
            if (interactive) { std::cout << "> " << std::flush; }
            if (!std::getline(std::cin, line)) break;
            if (line == "quit" || line == "exit") break;
            execute(m, line, interactive);
        }
    }
    return 0;
}
