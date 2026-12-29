// 实验四：百万条计量检测记录排序（自编向量上的四种排序 + 外部多路归并）
// 编译：c++ -std=c++17 -O2 exp/exp4/main.cpp -o exp4
#include "../../mystl/binary_heap.h"
#include "../../mystl/sort.h"
#include "../../mystl/vector.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

namespace {

struct Record {
    int id = 0;
    int station = 0;
    int err = 0;
};

struct AbsLess {
    bool operator()(const Record& a, const Record& b) const {
        int x = std::abs(a.err), y = std::abs(b.err);
        if (x != y) return x < y;
        return a.id < b.id; // 等绝对误差时按编号定序，便于核对
    }
};

// 基于 fread 缓冲的快速整数扫描器
class RecordReader {
    FILE* f_;
    char buf_[1 << 20];
    std::size_t pos_ = 0, len_ = 0;

    int get_char() {
        if (pos_ >= len_) {
            len_ = std::fread(buf_, 1, sizeof(buf_), f_);
            pos_ = 0;
            if (len_ == 0) return -1;
        }
        return static_cast<unsigned char>(buf_[pos_++]);
    }

public:
    explicit RecordReader(const std::string& path) : f_(std::fopen(path.c_str(), "rb")) {}
    ~RecordReader() { if (f_) std::fclose(f_); }
    RecordReader(const RecordReader&) = delete;
    RecordReader& operator=(const RecordReader&) = delete;
    bool ok() const { return f_ != nullptr; }

    bool next_int(int& out) {
        int c = get_char();
        while (c != -1 && c != '-' && (c < '0' || c > '9')) c = get_char();
        if (c == -1) return false;
        int sign = 1;
        if (c == '-') { sign = -1; c = get_char(); }
        int v = 0;
        while (c >= '0' && c <= '9') { v = v * 10 + (c - '0'); c = get_char(); }
        out = v * sign;
        return true;
    }

    bool next_record(Record& r) {
        return next_int(r.id) && next_int(r.station) && next_int(r.err);
    }
};

bool load_records(const std::string& path, mystl::vector<Record>& out) {
    RecordReader rd(path);
    if (!rd.ok()) return false;
    int n = 0;
    if (!rd.next_int(n) || n < 0) return false;
    out.clear();
    out.reserve(static_cast<std::size_t>(n));
    Record r;
    for (int i = 0; i < n; ++i) {
        if (!rd.next_record(r)) return false;
        out.push_back(r);
    }
    return out.size() == static_cast<std::size_t>(n);
}

void write_records(const std::string& path, const mystl::vector<Record>& a) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::cerr << "无法写入 " << path << "\n"; return; }
    std::fprintf(f, "%zu\n", a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        std::fprintf(f, "%d %d %d\n", a[i].id, a[i].station, a[i].err);
    }
    std::fclose(f);
}

struct Summary {
    long long p50 = 0, p95 = 0, p99 = 0, maxAbs = 0, outOfTol = 0;
};

// 最近秩法：ceil(p*n)，用整数运算避免浮点误差
std::size_t nearest_rank(std::size_t n, long long num, long long den) {
    if (n == 0) return 0;
    return static_cast<std::size_t>((num * static_cast<long long>(n) + den - 1) / den);
}

Summary summarize(const mystl::vector<Record>& sorted) {
    Summary s;
    const std::size_t n = sorted.size();
    if (n == 0) return s;
    s.p50 = std::abs(sorted[nearest_rank(n, 50, 100) - 1].err);
    s.p95 = std::abs(sorted[nearest_rank(n, 95, 100) - 1].err);
    s.p99 = std::abs(sorted[nearest_rank(n, 99, 100) - 1].err);
    s.maxAbs = std::abs(sorted[n - 1].err);
    for (std::size_t i = 0; i < n; ++i) {
        if (std::abs(sorted[i].err) > 100) ++s.outOfTol;
    }
    return s;
}

bool check_sorted(const mystl::vector<Record>& a) {
    AbsLess cmp;
    for (std::size_t i = 1; i < a.size(); ++i) {
        if (cmp(a[i], a[i - 1])) return false;
    }
    return true;
}

double median3(double a, double b, double c) {
    if (a > b) std::swap(a, b);
    if (b > c) std::swap(b, c);
    if (a > b) std::swap(a, b);
    return b;
}

void print_stats(const std::string& name, const mystl::SortStats& st, std::size_t n, bool showCounts) {
    long long aux = 0;
    if (name == "归并") aux = static_cast<long long>(n * sizeof(Record));
    else if (name == "快速") aux = static_cast<long long>(std::ceil(std::log2(static_cast<double>(n > 1 ? n : 2))) * sizeof(Record));
    else aux = static_cast<long long>(sizeof(Record)); // 临时 key/pivot
    std::cout << std::left << std::setw(8) << name;
    if (showCounts) {
        std::cout << std::right << std::setw(14) << st.comparisons
                  << std::setw(14) << st.moves;
    }
    std::cout << std::right << std::setw(10) << std::fixed << std::setprecision(2) << st.elapsed_ms
              << std::setw(12) << aux << " B\n";
}

enum Algo { Shell, Quick, Merge, Heap, Insertion };

void run_one(Algo algo, const mystl::vector<Record>& base, mystl::SortStats& out) {
    mystl::SortStats best;
    double bestTime = 1e30;
    for (int rep = 0; rep < 3; ++rep) {
        mystl::vector<Record> copy(base); // 复制在计时之外
        mystl::SortStats st = mystl::timed_sort([&](mystl::SortStats& s) {
            switch (algo) {
                case Shell: mystl::shell_sort(copy, AbsLess(), s); break;
                case Quick: mystl::quick_sort(copy, AbsLess(), s); break;
                case Merge: mystl::merge_sort(copy, AbsLess(), s); break;
                case Heap:  mystl::heap_sort(copy, AbsLess(), s); break;
                case Insertion: mystl::insertion_sort(copy, AbsLess(), s); break;
            }
        });
        if (!check_sorted(copy)) {
            std::cerr << "排序结果校验失败\n";
            std::exit(2);
        }
        if (st.elapsed_ms < bestTime) { bestTime = st.elapsed_ms; best = st; }
    }
    out = best;
}

void demo_shell_passes() {
    const std::string path = "exp/exp4/data/readings_demo.txt";
    mystl::vector<Record> rec;
    if (!load_records(path, rec)) {
        std::cerr << "无法打开 " << path << "\n";
        return;
    }
    std::cout << "== 8 条演示样例希尔排序逐趟结果（按绝对误差）==\n";
    const int gaps[] = {7, 3, 1};
    for (int g : gaps) {
        for (int i = g; i < static_cast<int>(rec.size()); ++i) {
            Record key = rec[i];
            int j = i;
            while (j >= g && std::abs(key.err) < std::abs(rec[j - g].err)) {
                rec[j] = rec[j - g];
                j -= g;
            }
            rec[j] = key;
        }
        std::cout << "增量 " << g << " 后：";
        for (std::size_t i = 0; i < rec.size(); ++i) {
            if (i) std::cout << " ";
            std::cout << std::abs(rec[i].err);
        }
        std::cout << "\n";
    }
    Summary s = summarize(rec);
    std::cout << "统计：P50=" << s.p50 << " P95=" << s.p95 << " P99=" << s.p99
              << " MAX=" << s.maxAbs << " OUT=" << s.outOfTol << "\n";
    std::cout << "导出清单前三行：";
    for (std::size_t i = 0; i < 3 && i < rec.size(); ++i) {
        if (i) std::cout << " | ";
        std::cout << rec[i].id << " " << rec[i].station << " " << rec[i].err;
    }
    std::cout << "\n";
}

void run_benchmarks() {
    const char* layouts[] = {"random", "nearly_sorted", "by_station"};
    const char* sizes[] = {"10000", "100000", "1000000"};
    const Algo algos[] = {Shell, Quick, Merge, Heap};
    const char* algoNames[] = {"希尔", "快速", "归并", "堆"};

    std::cout << "\n== 九份基准 × 四种排序（每组 3 次取最优耗时；比较/搬移为同组代表值）==\n";
    std::cout << std::left << std::setw(20) << "数据"
              << std::setw(8) << "算法"
              << std::right << std::setw(14) << "比较次数"
              << std::setw(14) << "搬移次数"
              << std::setw(10) << "耗时ms"
              << std::setw(12) << "辅助空间" << "\n";
    std::cout << std::string(78, '-') << "\n";

    for (const char* sz : sizes) {
        for (const char* layout : layouts) {
            std::string path = std::string("exp/exp4/data/benchmark/") + layout + "_" + sz + ".txt";
            mystl::vector<Record> base;
            if (!load_records(path, base)) {
                std::cerr << "跳过缺失基准: " << path << "\n";
                continue;
            }
            std::string label = std::string(layout) + "_" + sz;
            for (int a = 0; a < 4; ++a) {
                mystl::SortStats st;
                run_one(algos[a], base, st);
                std::cout << std::left << std::setw(20) << label;
                print_stats(algoNames[a], st, base.size(), true);
            }
            if (std::string(sz) == "1000000") {
                mystl::vector<Record> sorted(base);
                mystl::SortStats st;
                mystl::quick_sort(sorted, AbsLess(), st);
                Summary s = summarize(sorted);
                std::cout << "  [" << label << "] P50=" << s.p50 << " P95=" << s.p95
                          << " P99=" << s.p99 << " MAX=" << s.maxAbs << " OUT=" << s.outOfTol << "\n";
            }
        }
    }

    std::cout << "\n== 1 万条：直接插入排序 vs 希尔排序 ==\n";
    std::cout << std::left << std::setw(20) << "数据" << std::setw(8) << "算法"
              << std::right << std::setw(14) << "比较次数" << std::setw(14) << "搬移次数"
              << std::setw(10) << "耗时ms" << std::setw(12) << "辅助空间" << "\n";
    std::cout << std::string(78, '-') << "\n";
    for (const char* layout : layouts) {
        std::string path = std::string("exp/exp4/data/benchmark/") + layout + "_10000.txt";
        mystl::vector<Record> base;
        if (!load_records(path, base)) continue;
        std::string label = std::string(layout) + "_10000";
        const Algo pairAlgos[] = {Shell, Insertion};
        for (int a = 0; a < 2; ++a) {
            mystl::SortStats st;
            run_one(pairAlgos[a], base, st);
            std::cout << std::left << std::setw(20) << label;
            print_stats(a == 0 ? "希尔" : "插入", st, base.size(), true);
        }
    }
}

// ---------- 选做：外部排序（每段至多 100000 条，自编完全二叉堆多路归并） ----------

struct ChunkItem {
    Record rec;
    int runIndex;
};

struct ChunkGreater {
    AbsLess less;
    bool operator()(const ChunkItem& a, const ChunkItem& b) const {
        if (less(a.rec, b.rec)) return false;
        if (less(b.rec, a.rec)) return true;
        return a.runIndex > b.runIndex;
    }
};

struct ChunkFile {
    FILE* f = nullptr;
    bool read_next(ChunkItem& item) {
        return std::fread(&item.rec, sizeof(Record), 1, f) == 1;
    }
};

long long peak_rss_bytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<long long>(pmc.PeakWorkingSetSize);
    }
#endif
    return 0;
}

bool external_sort(const std::string& input, const std::string& output, const std::string& tmpDir) {
    constexpr std::size_t CHUNK = 100000;
    auto t0 = std::chrono::steady_clock::now();

    std::filesystem::create_directories(tmpDir);

    RecordReader rd(input);
    if (!rd.ok()) { std::cerr << "无法打开外部排序输入: " << input << "\n"; return false; }
    int total = 0;
    if (!rd.next_int(total)) return false;

    mystl::vector<ChunkFile> runs;
    mystl::vector<std::string> runPaths;
    mystl::vector<Record> buf;
    buf.reserve(CHUNK);
    long long tempBytes = 0;

    Record r;
    while (rd.next_record(r)) {
        buf.push_back(r);
        if (buf.size() == CHUNK) {
            mystl::SortStats st;
            mystl::quick_sort(buf, AbsLess(), st);
            std::string p = tmpDir + "/run_" + std::to_string(runPaths.size()) + ".bin";
            FILE* f = std::fopen(p.c_str(), "wb");
            if (!f) { std::cerr << "无法创建临时分段 " << p << "\n"; return false; }
            std::fwrite(buf.data(), sizeof(Record), buf.size(), f);
            std::fclose(f);
            tempBytes += static_cast<long long>(buf.size() * sizeof(Record));
            runPaths.push_back(p);
            ChunkFile cf;
            cf.f = std::fopen(p.c_str(), "rb");
            runs.push_back(cf);
            buf.clear();
        }
    }
    if (!buf.empty()) {
        mystl::SortStats st;
        mystl::quick_sort(buf, AbsLess(), st);
        std::string p = tmpDir + "/run_" + std::to_string(runPaths.size()) + ".bin";
        FILE* f = std::fopen(p.c_str(), "wb");
        if (!f) return false;
        std::fwrite(buf.data(), sizeof(Record), buf.size(), f);
        std::fclose(f);
        tempBytes += static_cast<long long>(buf.size() * sizeof(Record));
        runPaths.push_back(p);
        ChunkFile cf;
        cf.f = std::fopen(p.c_str(), "rb");
        runs.push_back(cf);
        buf.clear();
    }

    const std::size_t k = runs.size();
    mystl::binary_heap<ChunkItem, ChunkGreater> pq{ChunkGreater()};
    for (std::size_t i = 0; i < k; ++i) {
        ChunkItem item;
        item.runIndex = static_cast<int>(i);
        if (runs[i].read_next(item)) pq.push(item);
    }

    FILE* out = std::fopen(output.c_str(), "wb");
    if (!out) { std::cerr << "无法写入外排结果 " << output << "\n"; return false; }
    std::fprintf(out, "%d\n", total);
    long long written = 0;
    while (!pq.empty()) {
        ChunkItem cur = pq.extract();
        std::fprintf(out, "%d %d %d\n", cur.rec.id, cur.rec.station, cur.rec.err);
        ++written;
        if (runs[cur.runIndex].read_next(cur)) pq.push(cur);
    }
    std::fclose(out);

    for (std::size_t i = 0; i < k; ++i) {
        if (runs[i].f) std::fclose(runs[i].f);
        std::filesystem::remove(runPaths[i]);
    }
    std::error_code ec;
    std::filesystem::remove(tmpDir, ec);

    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    mystl::vector<Record> check;
    if (!load_records(output, check) || !check_sorted(check)) {
        std::cerr << "外部排序输出校验失败\n";
        return false;
    }
    Summary s = summarize(check);
    std::cout << "\n== 外部排序（每段最多 100000 条，堆中每段保留 1 条候选）==\n";
    std::cout << "输入：" << input << "\n输出：" << output << "\n";
    std::cout << "分段数：" << k << "  输出记录数：" << written
              << "  总耗时：" << std::fixed << std::setprecision(2) << ms << " ms\n";
    std::cout << "进程峰值内存：" << peak_rss_bytes() / (1024 * 1024) << " MiB"
              << "  临时分段空间：" << tempBytes / (1024 * 1024) << " MiB\n";
    std::cout << "统计：P50=" << s.p50 << " P95=" << s.p95 << " P99=" << s.p99
              << " MAX=" << s.maxAbs << " OUT=" << s.outOfTol << "\n";
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc > 1 && std::string(argv[1]) == "--export") {
        if (argc < 4) { std::cerr << "用法: exp4 --export <输入文件> <输出文件>\n"; return 1; }
        mystl::vector<Record> rec;
        if (!load_records(argv[2], rec)) { std::cerr << "无法读取 " << argv[2] << "\n"; return 1; }
        mystl::SortStats st;
        mystl::quick_sort(rec, AbsLess(), st);
        write_records(argv[3], rec);
        Summary s = summarize(rec);
        std::cout << "已导出 " << argv[3] << "；P50=" << s.p50 << " P95=" << s.p95
                  << " P99=" << s.p99 << " MAX=" << s.maxAbs << " OUT=" << s.outOfTol << "\n";
        return 0;
    }

    if (argc > 1 && std::string(argv[1]) == "--external") {
        if (argc < 3) { std::cerr << "用法: exp4 --external <输入文件> [输出文件]\n"; return 1; }
        std::string out = argc > 3 ? argv[3] : "exp/exp4/data/external/sorted_external.txt";
        return external_sort(argv[2], out, "exp/exp4/data/external/tmp_runs") ? 0 : 1;
    }

    if (argc > 1 && std::string(argv[1]) == "--external-all") {
        external_sort("exp/exp4/data/external/arrival_1000000.txt",
                      "exp/exp4/data/external/sorted_1000000.txt",
                      "exp/exp4/data/external/tmp_runs_1m");
        external_sort("exp/exp4/data/external/arrival_10000000.txt",
                      "exp/exp4/data/external/sorted_10000000.txt",
                      "exp/exp4/data/external/tmp_runs_10m");
        return 0;
    }

    if (argc > 1) {
        mystl::vector<Record> rec;
        if (!load_records(argv[1], rec)) { std::cerr << "无法读取 " << argv[1] << "\n"; return 1; }
        mystl::SortStats st;
        mystl::shell_sort(rec, AbsLess(), st);
        Summary s = summarize(rec);
        std::cout << "记录数：" << rec.size() << "  比较：" << st.comparisons
                  << "  搬移：" << st.moves << "  耗时：" << st.elapsed_ms << " ms\n";
        std::cout << "P50=" << s.p50 << " P95=" << s.p95 << " P99=" << s.p99
                  << " MAX=" << s.maxAbs << " OUT=" << s.outOfTol << "\n";
        return 0;
    }

    demo_shell_passes();
    run_benchmarks();

    const std::string ext1m = "exp/exp4/data/external/arrival_1000000.txt";
    {
        std::ifstream probe(ext1m.c_str());
        if (probe) {
            probe.close();
            external_sort(ext1m, "exp/exp4/data/external/sorted_1000000.txt",
                          "exp/exp4/data/external/tmp_runs_1m");
        }
    }
    return 0;
}
