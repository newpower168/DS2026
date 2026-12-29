// 实验二：Huffman 文本编解码（自编二叉树 + 完全二叉堆 + 位图）
// 编译：c++ -std=c++17 -O2 exp/exp2/main.cpp -o exp2
#include "../../mystl/binary_heap.h"
#include "../../mystl/binary_tree.h"
#include "../../mystl/bitmap.h"
#include "../../mystl/vector.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

struct HuffData {
    char ch = 0;
    long long weight = 0;
    bool leaf = false;
    int order = 0; // 用于同频时稳定打破平局
};

using HuffTree = mystl::BinaryTree<HuffData>;
using HuffNode = mystl::BinaryTreeNode<HuffData>;

// 最小堆比较器：权重小者优先；同频时按创建次序决定先后
struct TreeGreater {
    bool operator()(const HuffTree* a, const HuffTree* b) const {
        const HuffData& x = a->root()->data;
        const HuffData& y = b->root()->data;
        if (x.weight != y.weight) return x.weight > y.weight;
        return x.order > y.order;
    }
};

struct CodeEntry {
    char ch;
    long long weight;
    mystl::bitmap bits;
};

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

bool file_exists(const std::string& path) {
    std::ifstream in(path);
    return static_cast<bool>(in);
}

// 仅统计 A-Z，大小写统一为小写
mystl::vector<long long> count_letters(const std::string& corpus) {
    mystl::vector<long long> freq(26, 0);
    for (unsigned char c : corpus) {
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
        if (c >= 'a' && c <= 'z') ++freq[c - 'a'];
    }
    return freq;
}

std::string filter_text(const std::string& text) {
    std::string out;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
        if (c >= 'a' && c <= 'z') out.push_back(static_cast<char>(c));
    }
    return out;
}

HuffTree* build_huffman_tree(const mystl::vector<long long>& freq) {
    mystl::binary_heap<HuffTree*, TreeGreater> pq;
    int order = 0;
    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            HuffData d{static_cast<char>('a' + i), freq[i], true, order++};
            pq.push(new HuffTree(d));
        }
    }
    if (pq.empty()) return nullptr;
    while (pq.size() > 1) {
        HuffTree* a = pq.extract();
        HuffTree* b = pq.extract();
        long long w = a->root()->data.weight + b->root()->data.weight;
        HuffData d{0, w, false, order++};
        HuffTree* parent = new HuffTree(HuffTree::merge(std::move(*a), std::move(*b), d));
        delete a;
        delete b;
        pq.push(parent);
    }
    return pq.extract();
}

void collect_codes(const HuffNode* p, mystl::bitmap& cur, mystl::vector<CodeEntry>& codes) {
    if (!p) return;
    if (p->data.leaf) {
        codes.push_back(CodeEntry{p->data.ch, p->data.weight, cur});
        return;
    }
    cur.push_back(false); // 左分支记 0
    collect_codes(p->left, cur, codes);
    cur.resize(cur.size() - 1);
    cur.push_back(true);  // 右分支记 1
    collect_codes(p->right, cur, codes);
    cur.resize(cur.size() - 1);
}

mystl::vector<CodeEntry> generate_codes(const HuffTree* tree) {
    mystl::vector<CodeEntry> codes;
    if (!tree) return codes;
    if (tree->root()->data.leaf) {
        mystl::bitmap b;
        b.push_back(false); // 单字母约定编码为 0
        codes.push_back(CodeEntry{tree->root()->data.ch, tree->root()->data.weight, b});
        return codes;
    }
    mystl::bitmap cur;
    collect_codes(tree->root(), cur, codes);
    return codes;
}

bool encode(const mystl::vector<CodeEntry>& codes, const std::string& filtered,
            mystl::bitmap& out, std::string& error) {
    for (char ch : filtered) {
        const CodeEntry* entry = nullptr;
        for (std::size_t i = 0; i < codes.size(); ++i) {
            if (codes[i].ch == ch) { entry = &codes[i]; break; }
        }
        if (!entry) {
            error = std::string("码表未收录字母 '") + ch + "'";
            return false;
        }
        out.append(entry->bits);
    }
    return true;
}

std::string decode(const HuffTree* tree, const mystl::bitmap& bits, bool& ok) {
    ok = true;
    if (!tree) { ok = false; return ""; }
    if (bits.empty()) return "";
    if (tree->root()->data.leaf) {
        // 单字母树：每个 0 对应一个该字母，非 0 视为非法位串
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits.test(i)) { ok = false; return ""; }
        }
        return std::string(bits.size(), tree->root()->data.ch);
    }
    std::string text;
    const HuffNode* cur = tree->root();
    for (std::size_t i = 0; i < bits.size(); ++i) {
        cur = bits.test(i) ? cur->right : cur->left;
        if (!cur) { ok = false; return ""; }
        if (cur->data.leaf) {
            text.push_back(cur->data.ch);
            cur = tree->root();
        }
    }
    if (cur != tree->root()) ok = false; // 末尾位串被截断
    return text;
}

void print_codes(const mystl::vector<CodeEntry>& codes) {
    std::cout << "码表（字母 频数 码字）：\n";
    for (std::size_t i = 0; i < codes.size(); ++i) {
        std::cout << codes[i].ch << " " << codes[i].weight << " " << codes[i].bits.to_string() << "\n";
    }
}

void run_case(const mystl::vector<long long>& freq, const std::string& text,
              const std::string& title, bool showAllCodes = true) {
    std::cout << "\n== " << title << " ==\n";
    long long total = 0;
    std::cout << "字母频数：";
    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) { std::cout << static_cast<char>('a' + i) << "=" << freq[i] << " "; total += freq[i]; }
    }
    std::cout << "\n频数总计：" << total << "\n";
    HuffTree* tree = build_huffman_tree(freq);
    if (!tree) {
        std::cout << "错误：空语料，无法建树\n";
        return;
    }
    mystl::vector<CodeEntry> codes = generate_codes(tree);
    long long payloadBits = 0;
    for (std::size_t i = 0; i < codes.size(); ++i) {
        payloadBits += codes[i].weight * static_cast<long long>(codes[i].bits.size());
    }
    if (showAllCodes) print_codes(codes);
    else std::cout << "（码表共 " << codes.size() << " 项，已省略打印）\n";
    std::cout << "按频数计算的全文有效载荷：" << payloadBits << " 位\n";

    std::string filtered = filter_text(text);
    mystl::bitmap bits;
    std::string err;
    if (!encode(codes, filtered, bits, err)) {
        std::cout << "待编码文本：" << text << "\n错误：" << err << "\n";
        delete tree;
        return;
    }
    std::string bitstr = bits.to_string();
    std::cout << "待编码文本：" << text << "\n过滤转小写后：" << filtered << "\n";
    if (bitstr.size() <= 200) std::cout << "编码位串：" << bitstr << "\n";
    else std::cout << "编码位串（前 120 位）：" << bitstr.substr(0, 120) << "...\n";
    std::cout << "有效位数：" << bits.size() << "\n";
    bool ok = false;
    std::string decoded = decode(tree, bits, ok);
    std::cout << "解码文本：" << decoded << (ok ? "（校验通过）" : "（位串非法或截断）") << "\n";
    delete tree;
}

bool read_frequency_file(const std::string& path, mystl::vector<long long>& freq) {
    std::ifstream in(path);
    if (!in) return false;
    freq.assign(26, 0);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        char ch; long long f;
        if (!(iss >> ch >> f)) continue;
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        if (ch >= 'a' && ch <= 'z') freq[ch - 'a'] = f;
    }
    return true;
}

void run_demo() {
    const std::string tiny = "exp/exp2/data/tiny_aaabbc.txt";
    const std::string training = "exp/exp2/data/training_letters.txt";
    const std::string avalon = "exp/exp2/data/avalon_frequencies.txt";

    if (file_exists(tiny)) {
        std::string s = read_file(tiny);
        run_case(count_letters(s), s, "样例 aaabbc（语料与待编码文本相同）");
    } else {
        run_case(count_letters("aaabbc"), "aaabbc", "样例 aaabbc");
    }

    if (file_exists(training)) {
        std::string corpus = read_file(training);
        run_case(count_letters(corpus), "Mira has a dream!", "英文正文频数统计与编解码", false);
    }

    if (file_exists(avalon)) {
        mystl::vector<long long> freq;
        if (read_frequency_file(avalon, freq)) {
            run_case(freq, "Dream!", "《I Have a Dream》参考频数演讲码表", true);
        }
    }

    run_case(count_letters("aaaa"), "aa", "单字母语料 aaaa");
    run_case(count_letters(""), "abc", "空语料检测");
    run_case(count_letters("aaabbc"), "aaabbcz", "码表未收录字母错误检测");
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc == 1) {
        run_demo();
        return 0;
    }

    int idx = 1;
    mystl::vector<long long> freq;
    bool fromFreqFile = false;
    if (std::string(argv[1]) == "--freq") {
        fromFreqFile = true;
        if (argc < 3) { std::cerr << "用法: exp2 --freq <频数文件> [待编码文本或文件]\n"; return 1; }
        if (!read_frequency_file(argv[2], freq)) {
            std::cerr << "无法打开频数文件: " << argv[2] << "\n";
            return 1;
        }
        idx = 3;
    } else {
        std::string corpus = read_file(argv[1]);
        if (corpus.empty() && !file_exists(argv[1])) {
            std::cerr << "无法打开语料文件: " << argv[1] << "\n";
            return 1;
        }
        freq = count_letters(corpus);
        idx = 2;
    }

    std::string text;
    if (idx < argc) {
        if (file_exists(argv[idx])) text = read_file(argv[idx]);
        else text = argv[idx];
    } else {
        // 未给待编码文本时，将语料自身作为待编码文本（--freq 模式则提示错误）
        if (fromFreqFile) text = "";
        else text = read_file(argv[1]);
    }

    run_case(freq, text, fromFreqFile ? "自定义参考频数编解码" : "自定义语料编解码");
    return 0;
}
