// 实验一：表达式计算器（自编双栈 + 优先级与结合性 + 一元正负号）
// 编译：c++ -std=c++17 -O2 exp/exp1/main.cpp -o exp1
#include "../../mystl/stack.h"
#include "../../mystl/vector.h"

#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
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

struct EvalResult {
    bool ok = false;
    double value = 0.0;
    std::string error;
};

enum class TokKind { Number, BinaryOp, UnaryMinus, LParen, RParen };

struct Token {
    TokKind kind;
    double num = 0.0;
    char op = 0;
};

struct ExprError {
    std::string message;
};

int precedence(char op) {
    if (op == '(') return 0;
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    if (op == 'u') return 3; // 一元负号
    return -1;
}

// 将一行中缀表达式切分为记号；expectOperand 跟踪一元/二元位置
mystl::vector<Token> tokenize(const std::string& line) {
    mystl::vector<Token> tokens;
    bool expectOperand = true;
    std::size_t i = 0;
    const std::size_t n = line.size();
    while (i < n) {
        unsigned char c = static_cast<unsigned char>(line[i]);
        if (std::isspace(c)) { ++i; continue; }

        if (std::isdigit(c) || c == '.') {
            if (!expectOperand) throw ExprError{"缺操作数或运算符"};
            std::size_t start = i;
            int dots = 0, digits = 0;
            while (i < n && (std::isdigit(static_cast<unsigned char>(line[i])) || line[i] == '.')) {
                if (line[i] == '.') ++dots; else ++digits;
                ++i;
            }
            if (dots > 1 || digits == 0 || (i < n && (std::isalpha(static_cast<unsigned char>(line[i])) || line[i] == '_'))) {
                throw ExprError{"非法字符"};
            }
            double value = 0.0;
            try {
                value = std::stod(line.substr(start, i - start));
            } catch (...) {
                throw ExprError{"非法字符"};
            }
            tokens.push_back(Token{TokKind::Number, value, 0});
            expectOperand = false;
            continue;
        }

        if (c == '+' || c == '-') {
            if (expectOperand) {
                if (c == '-') tokens.push_back(Token{TokKind::UnaryMinus, 0.0, 'u'});
                // 一元正号直接忽略
                ++i;
                continue; // 仍期待操作数
            }
            tokens.push_back(Token{TokKind::BinaryOp, 0.0, static_cast<char>(c)});
            expectOperand = true;
            ++i;
            continue;
        }

        if (c == '*' || c == '/') {
            if (expectOperand) throw ExprError{"缺操作数或运算符"};
            tokens.push_back(Token{TokKind::BinaryOp, 0.0, static_cast<char>(c)});
            expectOperand = true;
            ++i;
            continue;
        }

        if (c == '(') {
            if (!expectOperand) throw ExprError{"缺操作数或运算符"};
            tokens.push_back(Token{TokKind::LParen, 0.0, '('});
            expectOperand = true;
            ++i;
            continue;
        }

        if (c == ')') {
            if (expectOperand) throw ExprError{"缺操作数或运算符"};
            tokens.push_back(Token{TokKind::RParen, 0.0, ')'});
            expectOperand = false;
            ++i;
            continue;
        }

        throw ExprError{"非法字符"};
    }
    if (expectOperand) throw ExprError{"缺操作数或运算符"};
    return tokens;
}

EvalResult evaluate(const std::string& line) {
    EvalResult res;
    try {
        mystl::vector<Token> tokens = tokenize(line);
        if (tokens.size() == 0) throw ExprError{"空表达式"};

        mystl::stack<double> values;
        mystl::stack<char> ops;

        auto reduce = [&]() {
            if (ops.empty()) throw ExprError{"缺操作数或运算符"};
            char op = ops.top();
            ops.pop();
            if (op == 'u') {
                if (values.size() < 1) throw ExprError{"缺操作数或运算符"};
                double a = values.top(); values.pop();
                values.push(-a);
                return;
            }
            if (values.size() < 2) throw ExprError{"缺操作数或运算符"};
            double b = values.top(); values.pop();
            double a = values.top(); values.pop();
            double r = 0.0;
            switch (op) {
                case '+': r = a + b; break;
                case '-': r = a - b; break;
                case '*': r = a * b; break;
                case '/':
                    if (std::fabs(b) < 1e-12) throw ExprError{"除零错误"};
                    r = a / b;
                    break;
                default: throw ExprError{"非法字符"};
            }
            values.push(r);
        };

        for (std::size_t i = 0; i < tokens.size(); ++i) {
            const Token& tk = tokens[i];
            if (tk.kind == TokKind::Number) {
                values.push(tk.num);
            } else if (tk.kind == TokKind::UnaryMinus) {
                ops.push('u');
            } else if (tk.kind == TokKind::LParen) {
                ops.push('(');
            } else if (tk.kind == TokKind::RParen) {
                while (!ops.empty() && ops.top() != '(') reduce();
                if (ops.empty()) throw ExprError{"括号不匹配"};
                ops.pop(); // 丢弃左括号
            } else { // 二元运算符：同级左结合，故 >= 时归约
                while (!ops.empty() && ops.top() != '(' &&
                       precedence(ops.top()) >= precedence(tk.op)) reduce();
                ops.push(tk.op);
            }
        }
        while (!ops.empty()) {
            if (ops.top() == '(') throw ExprError{"括号不匹配"};
            reduce();
        }
        if (values.size() != 1) throw ExprError{"缺操作数或运算符"};
        res.ok = true;
        res.value = values.top();
    } catch (const ExprError& e) {
        res.ok = false;
        res.error = e.message;
    }
    return res;
}

std::string format_number(double v) {
    if (!std::isfinite(v)) return "数值溢出";
    if (std::fabs(v - std::round(v)) < 1e-9) return std::to_string(static_cast<long long>(std::llround(v)));
    std::ostringstream oss;
    oss << std::setprecision(10) << v;
    std::string s = oss.str();
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

std::string process_line(const std::string& line) {
    EvalResult r = evaluate(line);
    return r.ok ? format_number(r.value) : ("错误：" + r.error);
}

void process_stream(std::istream& in, std::ostream& out, bool numbered = false) {
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (numbered) out << lineNo << ": " << line << " => " << process_line(line) << "\n";
        else out << process_line(line) << "\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc > 1) {
        std::ifstream fin(argv[1]);
        if (!fin) {
            std::cerr << "无法打开表达式文件: " << argv[1] << "\n";
            return 1;
        }
        process_stream(fin, std::cout, true);
        return 0;
    }

    if (!STDIN_IS_TTY) {
        // 管道/重定向输入：逐行读取并按行输出结果或错误类型
        process_stream(std::cin, std::cout, false);
        return 0;
    }

    const std::string dataPath = "exp/exp1/data/expressions.txt";
    std::ifstream fin(dataPath);
    if (fin) {
        std::cout << "== 数据文件 " << dataPath << " 逐行求值 ==\n";
        process_stream(fin, std::cout, true);
    } else {
        const char* demo[] = {
            "2 + 3 * (4 - 1)", "8 / 4 / 2", "10.5 + 0.5",
            "1 / (2 - 2)", "(1 + 2", "3 +", "2 + a", "2 * -(3 + 4)"
        };
        std::cout << "== 演示算例 ==\n";
        for (int i = 0; i < 8; ++i) {
            std::cout << (i + 1) << ": " << demo[i] << " => " << process_line(demo[i]) << "\n";
        }
    }

    std::cout << "== 交互模式（输入表达式回车，输入 quit 退出）==\n";
    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line == "quit" || line == "exit") break;
        std::cout << process_line(line) << "\n";
    }
    return 0;
}
