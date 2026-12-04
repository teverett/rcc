#include "M68kAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rcc {

namespace {

struct AsmError {
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError{msg}; }

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// --- Expressions ------------------------------------------------------------------------------

struct Node;
using NodeP = std::shared_ptr<Node>;
struct Node {
    enum Kind { Num, Sym, Unary, Binary } kind = Num;
    int64_t num = 0;
    std::string sym;
    char op = 0;
    NodeP a, b;
};

// Recursive-descent parser for `| ^ & << >> + - * / %` with C precedence, unary `- + ~`, and
// parentheses. Numbers are decimal, `0x`/`$` hex, `%`/`0b` binary, `@` octal, or a 'c' character.
class ExprParser {
   public:
    explicit ExprParser(const std::string &text) : s_(text) {}

    NodeP parseAll() {
        NodeP n = parseOr();
        skipWs();
        if (pos_ != s_.size()) fail("unexpected '" + s_.substr(pos_) + "' in expression '" + s_ + "'");
        return n;
    }

   private:
    void skipWs() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t')) pos_++;
    }
    bool eat(const char *tok) {
        skipWs();
        size_t n = std::char_traits<char>::length(tok);
        if (s_.compare(pos_, n, tok) == 0) {
            pos_ += n;
            return true;
        }
        return false;
    }
    static NodeP bin(char op, NodeP a, NodeP b) {
        auto n = std::make_shared<Node>();
        n->kind = Node::Binary;
        n->op = op;
        n->a = std::move(a);
        n->b = std::move(b);
        return n;
    }
    NodeP parseOr() {
        NodeP n = parseXor();
        while (true) {
            skipWs();
            if (pos_ < s_.size() && s_[pos_] == '|') {
                pos_++;
                n = bin('|', n, parseXor());
            } else {
                return n;
            }
        }
    }
    NodeP parseXor() {
        NodeP n = parseAnd();
        while (eat("^")) n = bin('^', n, parseAnd());
        return n;
    }
    NodeP parseAnd() {
        NodeP n = parseShift();
        while (true) {
            skipWs();
            if (pos_ < s_.size() && s_[pos_] == '&') {
                pos_++;
                n = bin('&', n, parseShift());
            } else {
                return n;
            }
        }
    }
    NodeP parseShift() {
        NodeP n = parseAdd();
        while (true) {
            if (eat("<<")) {
                n = bin('<', n, parseAdd());
            } else if (eat(">>")) {
                n = bin('>', n, parseAdd());
            } else {
                return n;
            }
        }
    }
    NodeP parseAdd() {
        NodeP n = parseMul();
        while (true) {
            if (eat("+")) {
                n = bin('+', n, parseMul());
            } else if (eat("-")) {
                n = bin('-', n, parseMul());
            } else {
                return n;
            }
        }
    }
    NodeP parseMul() {
        NodeP n = parseUnary();
        while (true) {
            if (eat("*")) {
                n = bin('*', n, parseUnary());
            } else if (eat("/")) {
                n = bin('/', n, parseUnary());
            } else if (eat("%")) {
                n = bin('%', n, parseUnary());
            } else {
                return n;
            }
        }
    }
    NodeP parseUnary() {
        skipWs();
        if (pos_ < s_.size() && (s_[pos_] == '-' || s_[pos_] == '~' || s_[pos_] == '+')) {
            char op = s_[pos_++];
            auto n = std::make_shared<Node>();
            n->kind = Node::Unary;
            n->op = op;
            n->a = parseUnary();
            return n;
        }
        return parseAtom();
    }
    NodeP parseNumber(int base, size_t start) {
        size_t b = pos_;
        while (pos_ < s_.size() && std::isxdigit(static_cast<unsigned char>(s_[pos_]))) pos_++;
        std::string digits = s_.substr(b, pos_ - b);
        if (digits.empty() || (pos_ < s_.size() && isIdentChar(s_[pos_]))) {
            while (pos_ < s_.size() && isIdentChar(s_[pos_])) pos_++;
            fail("bad number '" + s_.substr(start, pos_ - start) + "'");
        }
        uint64_t v = 0;
        for (char c : digits) {
            int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : std::tolower(c) - 'a' + 10;
            if (d >= base) fail("bad number '" + s_.substr(start, pos_ - start) + "'");
            v = v * static_cast<uint64_t>(base) + static_cast<uint64_t>(d);
            if (v > 0xFFFFFFFFull) fail("number '" + s_.substr(start, pos_ - start) + "' doesn't fit in 32 bits");
        }
        auto n = std::make_shared<Node>();
        n->num = static_cast<int64_t>(v);
        return n;
    }
    NodeP parseAtom() {
        skipWs();
        if (pos_ >= s_.size()) fail("missing value in expression '" + s_ + "'");
        char c = s_[pos_];
        size_t start = pos_;
        if (c == '(') {
            pos_++;
            NodeP n = parseOr();
            if (!eat(")")) fail("missing ')' in expression '" + s_ + "'");
            return n;
        }
        if (c == '\'') {
            if (pos_ + 2 < s_.size() && s_[pos_ + 2] == '\'') {
                auto n = std::make_shared<Node>();
                n->num = static_cast<unsigned char>(s_[pos_ + 1]);
                pos_ += 3;
                return n;
            }
            fail("bad character constant in '" + s_ + "'");
        }
        if (c == '$') {
            pos_++;
            return parseNumber(16, start);
        }
        if (c == '%') {
            pos_++;
            return parseNumber(2, start);
        }
        if (c == '@') {
            pos_++;
            return parseNumber(8, start);
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            if (c == '0' && pos_ + 1 < s_.size() && (s_[pos_ + 1] == 'x' || s_[pos_ + 1] == 'X')) {
                pos_ += 2;
                return parseNumber(16, start);
            }
            if (c == '0' && pos_ + 1 < s_.size() && (s_[pos_ + 1] == 'b' || s_[pos_ + 1] == 'B') &&
                pos_ + 2 < s_.size() && (s_[pos_ + 2] == '0' || s_[pos_ + 2] == '1')) {
                pos_ += 2;
                return parseNumber(2, start);
            }
            return parseNumber(10, start);
        }
        if (isIdentStart(c)) {
            while (pos_ < s_.size() && isIdentChar(s_[pos_])) pos_++;
            auto n = std::make_shared<Node>();
            n->kind = Node::Sym;
            n->sym = s_.substr(start, pos_ - start);
            return n;
        }
        fail("unexpected '" + s_.substr(pos_) + "' in expression '" + s_ + "'");
    }

    const std::string &s_;
    size_t pos_ = 0;
};

NodeP parseExpr(const std::string &text) {
    if (trim(text).empty()) fail("missing expression");
    return ExprParser(text).parseAll();
}

bool hasSymbol(const NodeP &n) {
    if (!n) return false;
    return n->kind == Node::Sym || hasSymbol(n->a) || hasSymbol(n->b);
}

// `local` counts same-object labels (each +1 or -1 by sign) and `ext`/`extSign` an undefined
// symbol: in object mode a value is absolute only when both are zero, and relocatable only as
// exactly one label or one external symbol plus a constant.
struct Value {
    int64_t v = 0;
    int local = 0;
    std::string ext;
    int extSign = 0;
    bool known = true;
    bool absolute() const { return local == 0 && extSign == 0; }
};

// --- Operands ---------------------------------------------------------------------------------

struct Operand {
    enum Kind {
        Dn, An, Ind, PostInc, PreDec, Disp, Index, AbsW, AbsL, PCDisp, PCIndex, Imm, SR, CCR, USP, RegList,
        // 68010 MOVEC control registers.
        SFC, DFC, VBR,
    };
    Kind kind = Imm;
    int reg = 0;
    NodeP expr;
    bool pcLiteral = false;  // PCDisp/PCIndex written with a plain number: the displacement itself
    int idxReg = 0;
    bool idxIsA = false;
    bool idxLong = false;
    uint16_t mask = 0;  // RegList: bit 0 = d0 ... bit 7 = d7, bit 8 = a0 ... bit 15 = a7
    std::string text;
};

enum ModeBit : uint32_t {
    M_DN = 1, M_AN = 2, M_IND = 4, M_POST = 8, M_PRE = 16, M_DISP = 32, M_IDX = 64, M_ABSW = 128,
    M_ABSL = 256, M_PCD = 512, M_PCX = 1024, M_IMM = 2048,
};
constexpr uint32_t M_ALL = 4095;
constexpr uint32_t M_DATA = M_ALL & ~M_AN;
constexpr uint32_t M_MEM = M_DATA & ~M_DN;
constexpr uint32_t M_CTRL = M_IND | M_DISP | M_IDX | M_ABSW | M_ABSL | M_PCD | M_PCX;
constexpr uint32_t M_ALT = M_ALL & ~(M_PCD | M_PCX | M_IMM);
constexpr uint32_t M_DALT = M_DATA & M_ALT;
constexpr uint32_t M_MALT = M_MEM & M_ALT;
constexpr uint32_t M_CALT = M_CTRL & M_ALT;

uint32_t modeBit(const Operand &op) {
    switch (op.kind) {
        case Operand::Dn: return M_DN;
        case Operand::An: return M_AN;
        case Operand::Ind: return M_IND;
        case Operand::PostInc: return M_POST;
        case Operand::PreDec: return M_PRE;
        case Operand::Disp: return M_DISP;
        case Operand::Index: return M_IDX;
        case Operand::AbsW: return M_ABSW;
        case Operand::AbsL: return M_ABSL;
        case Operand::PCDisp: return M_PCD;
        case Operand::PCIndex: return M_PCX;
        case Operand::Imm: return M_IMM;
        default: return 0;
    }
}

std::string modeName(const Operand &op) {
    switch (op.kind) {
        case Operand::Dn: return "a data register";
        case Operand::An: return "an address register";
        case Operand::Ind: return "(An)";
        case Operand::PostInc: return "(An)+";
        case Operand::PreDec: return "-(An)";
        case Operand::Disp: return "d16(An)";
        case Operand::Index: return "d8(An,Xn)";
        case Operand::AbsW: return "an absolute short address";
        case Operand::AbsL: return "an absolute address";
        case Operand::PCDisp: return "d16(PC)";
        case Operand::PCIndex: return "d8(PC,Xn)";
        case Operand::Imm: return "an immediate";
        case Operand::SR: return "SR";
        case Operand::CCR: return "CCR";
        case Operand::USP: return "USP";
        case Operand::RegList: return "a register list";
        case Operand::SFC: return "SFC";
        case Operand::DFC: return "DFC";
        case Operand::VBR: return "VBR";
    }
    return "?";
}

// d0-d7 -> 0-7, a0-a7/sp -> 8-15, else -1.
int regIndex(const std::string &name) {
    std::string n = toLower(trim(name));
    if (n == "sp") return 15;
    if (n.size() == 2 && (n[0] == 'd' || n[0] == 'a') && n[1] >= '0' && n[1] <= '7') {
        return (n[0] == 'a' ? 8 : 0) + (n[1] - '0');
    }
    return -1;
}

bool isRegListText(const std::string &t) {
    if (t.find('/') == std::string::npos && t.find('-') == std::string::npos) return false;
    std::string cur;
    for (size_t i = 0; i <= t.size(); i++) {
        char c = i < t.size() ? t[i] : '/';
        if (c == '/' || c == '-') {
            if (regIndex(cur) < 0) return false;
            cur.clear();
        } else {
            cur += c;
        }
    }
    return true;
}

uint16_t parseRegList(const std::string &t) {
    uint16_t mask = 0;
    std::string item;
    std::istringstream in(t);
    while (std::getline(in, item, '/')) {
        size_t dash = item.find('-');
        int lo = regIndex(item.substr(0, dash));
        int hi = dash == std::string::npos ? lo : regIndex(item.substr(dash + 1));
        if (lo < 0 || hi < 0) fail("bad register list '" + t + "'");
        if (hi < lo) fail("register range '" + trim(item) + "' runs backwards");
        for (int r = lo; r <= hi; r++) mask = static_cast<uint16_t>(mask | (1u << r));
    }
    return mask;
}

// Parses "Xn", "Xn.w" or "Xn.l" (a 68000 index register; no scale factor).
void parseIndexReg(const std::string &raw, Operand &op) {
    std::string t = toLower(trim(raw));
    if (t.find('*') != std::string::npos) fail("a scaled index ('" + trim(raw) + "') is a 68020 addressing mode");
    std::string reg = t;
    op.idxLong = false;
    if (t.size() > 2 && t[t.size() - 2] == '.') {
        char s = t.back();
        if (s != 'w' && s != 'l') fail("index register size must be .w or .l in '" + trim(raw) + "'");
        op.idxLong = s == 'l';
        reg = t.substr(0, t.size() - 2);
    }
    int r = regIndex(reg);
    if (r < 0) fail("'" + trim(raw) + "' isn't an index register");
    op.idxReg = r & 7;
    op.idxIsA = r >= 8;
}

std::vector<std::string> splitTopLevel(const std::string &s, char sep) {
    std::vector<std::string> out;
    int depth = 0;
    bool quote = false;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"') quote = !quote;
        if (!quote) {
            if (c == '(') depth++;
            if (c == ')') depth--;
            if (c == '\'' && i + 2 < s.size() && s[i + 2] == '\'') {
                cur += s.substr(i, 3);
                i += 2;
                continue;
            }
            if (c == sep && depth == 0) {
                out.push_back(trim(cur));
                cur.clear();
                continue;
            }
        }
        cur += c;
    }
    out.push_back(trim(cur));
    return out;
}

Operand parseOperand(const std::string &raw) {
    Operand op;
    std::string t = trim(raw);
    op.text = t;
    if (t.empty()) fail("empty operand");
    std::string lower = toLower(t);
    if (t[0] == '#') {
        op.kind = Operand::Imm;
        op.expr = parseExpr(t.substr(1));
        return op;
    }
    if (int r = regIndex(t); r >= 0) {
        op.kind = r >= 8 ? Operand::An : Operand::Dn;
        op.reg = r & 7;
        return op;
    }
    if (lower == "sr") { op.kind = Operand::SR; return op; }
    if (lower == "ccr") { op.kind = Operand::CCR; return op; }
    if (lower == "usp") { op.kind = Operand::USP; return op; }
    if (lower == "sfc") { op.kind = Operand::SFC; return op; }
    if (lower == "dfc") { op.kind = Operand::DFC; return op; }
    if (lower == "vbr") { op.kind = Operand::VBR; return op; }
    if (lower == "pc") fail("'pc' can only be used as a base register, e.g. 'label(pc)'");
    if (isRegListText(t)) {
        op.kind = Operand::RegList;
        op.mask = parseRegList(t);
        return op;
    }
    if (t[0] == '[') fail("memory-indirect operand '" + t + "' is a 68020 addressing mode");
    // (An)+ and -(An)
    if (lower.size() >= 5 && lower[0] == '(' && lower.substr(lower.size() - 2) == ")+") {
        int r = regIndex(lower.substr(1, lower.size() - 3));
        if (r >= 8) {
            op.kind = Operand::PostInc;
            op.reg = r & 7;
            return op;
        }
        fail("'" + t + "': postincrement needs an address register");
    }
    if (lower.size() >= 5 && lower[0] == '-' && lower[1] == '(' && lower.back() == ')') {
        int r = regIndex(lower.substr(2, lower.size() - 3));
        if (r >= 8) {
            op.kind = Operand::PreDec;
            op.reg = r & 7;
            return op;
        }
        if (r >= 0) fail("'" + t + "': predecrement needs an address register");
    }
    // expr.w / expr.l absolute with an explicit size
    if (lower.size() > 2 && lower[lower.size() - 2] == '.' && (lower.back() == 'w' || lower.back() == 'l')) {
        op.kind = lower.back() == 'w' ? Operand::AbsW : Operand::AbsL;
        op.expr = parseExpr(t.substr(0, t.size() - 2));
        return op;
    }
    // disp(base[,index]) or (disp,base[,index]) or (base[,index])
    if (t.back() == ')') {
        int depth = 0;
        size_t open = std::string::npos;
        for (size_t i = t.size(); i-- > 0;) {
            if (t[i] == ')') depth++;
            if (t[i] == '(' && --depth == 0) {
                open = i;
                break;
            }
        }
        if (open != std::string::npos) {
            std::string prefix = trim(t.substr(0, open));
            std::vector<std::string> parts = splitTopLevel(t.substr(open + 1, t.size() - open - 2), ',');
            // Find the base register: in "(d,An,Xn)" it's the second part, otherwise the first.
            size_t baseAt = 0;
            if (prefix.empty() && parts.size() >= 2 && regIndex(parts[0]) < 0 && toLower(parts[0]) != "pc") {
                baseAt = 1;
            }
            std::string baseText = toLower(parts[baseAt]);
            int base = regIndex(baseText);
            bool isPc = baseText == "pc";
            if (base >= 0 || isPc) {
                std::string dispText = baseAt == 1 ? parts[0] : prefix;
                if (!prefix.empty() && baseAt == 1) fail("unrecognized operand '" + t + "'");
                size_t rest = parts.size() - baseAt - 1;
                if (rest > 1) fail("too many index registers in '" + t + "'");
                if (!isPc && base < 8) fail("'" + t + "': base register must be an address register or pc");
                if (rest == 1) parseIndexReg(parts[baseAt + 1], op);
                op.reg = base & 7;
                if (isPc) {
                    op.kind = rest ? Operand::PCIndex : Operand::PCDisp;
                    if (dispText.empty()) {
                        op.pcLiteral = true;
                        op.expr = parseExpr("0");
                    } else {
                        op.expr = parseExpr(dispText);
                        op.pcLiteral = !hasSymbol(op.expr);
                    }
                    return op;
                }
                if (rest == 1) {
                    op.kind = Operand::Index;
                    op.expr = parseExpr(dispText.empty() ? "0" : dispText);
                } else if (dispText.empty()) {
                    op.kind = Operand::Ind;
                } else {
                    op.kind = Operand::Disp;
                    op.expr = parseExpr(dispText);
                }
                return op;
            }
        }
    }
    op.kind = Operand::AbsL;
    op.expr = parseExpr(t);
    return op;
}

// --- Lines ------------------------------------------------------------------------------------

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Data, Space, Even, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    NodeP expr;               // Equate/Org/Space count
    char size = 0;            // Data/Space element size: 'b', 'w' or 'l'; Instr: suffix or 0
    std::vector<NodeP> data;  // Data values (a string becomes one node per byte)
    std::string mnemonic;     // Instr: without its size suffix
    std::vector<Operand> operands;
    int srcLine = 0;
    std::string text;
};

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
}

std::string stripComment(const std::string &raw) {
    bool quote = false;
    for (size_t i = 0; i < raw.size(); i++) {
        char c = raw[i];
        if (c == '"') quote = !quote;
        if (!quote && c == '\'' && i + 2 < raw.size() && raw[i + 2] == '\'') {
            i += 2;
            continue;
        }
        if (!quote && c == ';') return raw.substr(0, i);
    }
    return raw;
}

NodeP numNode(int64_t v) {
    auto n = std::make_shared<Node>();
    n->num = v;
    return n;
}

void parseDataItems(const std::string &rest, char size, Line &line) {
    for (const auto &item : splitTopLevel(rest, ',')) {
        if (item.size() >= 2 && item.front() == '"' && item.back() == '"') {
            if (size != 'b') fail("a string is only allowed in a byte data directive");
            for (size_t i = 1; i + 1 < item.size(); i++) {
                char c = item[i];
                if (c == '\\' && i + 2 < item.size()) {
                    char e = item[++i];
                    c = e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e == '0' ? '\0' : e;
                }
                line.data.push_back(numNode(static_cast<unsigned char>(c)));
            }
            continue;
        }
        line.data.push_back(parseExpr(item));
    }
}

Line parseLine(const std::string &raw) {
    Line line;
    std::string s = trim(stripComment(raw));
    line.text = s;
    if (!s.empty() && s[0] == '*') return line;
    while (!s.empty() && isIdentStart(s[0])) {
        size_t i = 0;
        while (i < s.size() && isIdentChar(s[i])) i++;
        if (i < s.size() && s[i] == ':') {
            line.labels.push_back(s.substr(0, i));
            s = trim(s.substr(i + 1));
        } else {
            break;
        }
    }
    line.text = s;
    if (s.empty()) return line;

    size_t i = 0;
    while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i])) && s[i] != '=') i++;
    std::string word = s.substr(0, i);
    std::string rest = trim(s.substr(i));

    if (!rest.empty() && rest[0] == '=') {
        line.kind = Line::Equate;
        line.equateName = word;
        line.expr = parseExpr(rest.substr(1));
        return line;
    }
    {
        size_t j = 0;
        while (j < rest.size() && !std::isspace(static_cast<unsigned char>(rest[j]))) j++;
        if (toLower(rest.substr(0, j)) == "equ") {
            line.kind = Line::Equate;
            line.equateName = word;
            line.expr = parseExpr(rest.substr(j));
            return line;
        }
    }

    std::string lowerWord = toLower(word);
    std::string base = lowerWord;
    char size = 0;
    if (size_t dot = lowerWord.find('.'); dot != std::string::npos) {
        base = lowerWord.substr(0, dot);
        std::string suffix = lowerWord.substr(dot + 1);
        if (suffix != "b" && suffix != "w" && suffix != "l" && suffix != "s") {
            fail("unknown size suffix '." + suffix + "' on '" + base + "'");
        }
        size = suffix[0];
    }

    if (base == "org") {
        line.kind = Line::Org;
        line.expr = parseExpr(rest);
        return line;
    }
    if (base == "__line") {
        line.kind = Line::DebugLine;
        line.debugLine = std::atoi(rest.c_str());
        return line;
    }
    if (base == "db" || base == "dw" || base == "dl" || base == "dc") {
        line.kind = Line::Data;
        line.size = base == "db" ? 'b' : base == "dw" ? 'w' : base == "dl" ? 'l' : (size ? size : 'w');
        if (base != "dc" && size) fail("'" + base + "' takes no size suffix");
        if (line.size == 's') fail("'dc' needs a .b, .w or .l size");
        if (rest.empty()) fail("'" + word + "' needs at least one value");
        parseDataItems(rest, line.size, line);
        return line;
    }
    if (base == "ds") {
        line.kind = Line::Space;
        line.size = size ? size : 'w';
        if (line.size == 's') fail("'ds' needs a .b, .w or .l size");
        line.expr = parseExpr(rest);
        return line;
    }
    if (base == "even") {
        if (!rest.empty()) fail("'even' takes no operand");
        line.kind = Line::Even;
        return line;
    }

    line.kind = Line::Instr;
    line.mnemonic = base;
    line.size = size;
    if (!rest.empty()) {
        for (const auto &o : splitTopLevel(rest, ',')) line.operands.push_back(parseOperand(o));
    }
    return line;
}

// Maps each physical line of the text to its C source line: `__asmline N` makes the following
// lines N, N+1, ...; `__asmline 0` ends the mapping.
std::vector<Line> parseProgram(const std::string &text) {
    std::vector<Line> lines;
    std::istringstream in(text);
    std::string raw;
    int mapped = 0;
    while (std::getline(in, raw)) {
        std::string t = trim(raw);
        if (t.compare(0, 9, "__asmline") == 0 && (t.size() == 9 || std::isspace(static_cast<unsigned char>(t[9])))) {
            mapped = std::atoi(t.c_str() + 9);
            continue;
        }
        int src = mapped;
        if (mapped > 0) mapped++;
        Line line;
        try {
            line = parseLine(raw);
        } catch (const AsmError &e) {
            fail(withSourceLine(src, trim(stripComment(raw)), e.msg));
        }
        line.srcLine = src;
        lines.push_back(std::move(line));
    }
    return lines;
}

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
};

const std::unordered_map<std::string, int> &conditionCodes() {
    static const std::unordered_map<std::string, int> codes = {
        {"t", 0},   {"f", 1},   {"hi", 2},  {"ls", 3},  {"cc", 4},  {"hs", 4},  {"cs", 5},  {"lo", 5},
        {"ne", 6},  {"eq", 7},  {"vc", 8},  {"vs", 9},  {"pl", 10}, {"mi", 11}, {"ge", 12}, {"lt", 13},
        {"gt", 14}, {"le", 15},
    };
    return codes;
}

// Mnemonics of later 680x0 parts, the 68881/68882 FPU, and the 68851 PMMU.
const std::unordered_map<std::string, std::string> &laterCpuMnemonics() {
    static const std::unordered_map<std::string, std::string> m = [] {
        std::unordered_map<std::string, std::string> r;
        for (const char *s : {"rtd", "movec", "moves", "bkpt"}) r[s] = "a 68010";
        for (const char *s : {"extb", "chk2", "cmp2", "cas", "cas2", "pack", "unpk", "bfchg", "bfclr", "bfexts",
                              "bfextu", "bfffo", "bfins", "bfset", "bftst", "callm", "rtm", "divsl", "divul",
                              "mulsl", "mulul"}) {
            r[s] = "a 68020";
        }
        for (const auto &kv : conditionCodes()) r["trap" + kv.first] = "a 68020";
        r["trapv"] = "";
        for (const char *s : {"move16", "cinv", "cpush", "pflush", "pflusha", "ptest", "pmove", "pload",
                              "prestore", "psave", "pvalid"}) {
            r[s] = "a 68030/68040 MMU or cache";
        }
        for (const char *s : {"fabs", "fadd", "fbeq", "fbne", "fcmp", "fdiv", "fmove", "fmovem", "fmul", "fneg",
                              "fnop", "frestore", "fsave", "fsqrt", "fsub", "ftst", "fint", "fintrz", "fsin",
                              "fcos", "fetox", "flogn", "fscale", "fsgldiv", "fsglmul", "ftrapeq", "fdbeq",
                              "fseq", "fmod", "frem"}) {
            r[s] = "a 68881/68882 FPU";
        }
        return r;
    }();
    return m;
}

// --- Two-pass assembly ------------------------------------------------------------------------
class Assembler {
   public:
    explicit Assembler(bool allowExternal, M68kCpu cpu) : allowExternal_(allowExternal), cpu_(cpu) {}

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    uint32_t pc() const { return orgBase_ + offset_; }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) defineLabel(lbl, pc());
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                Value v = eval(line.expr);
                if (!v.absolute() && stage_ == 2) fail("an equate needs an absolute value");
                equates_.insert(line.equateName);
                labels_[line.equateName] = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Org: {
                Value v = eval(line.expr);
                if (!v.absolute() || !v.known) fail("'org' needs an absolute, already-defined address");
                orgBase_ = static_cast<uint32_t>(v.v) - offset_;
                return;
            }
            case Line::Data:
                for (const auto &n : line.data) {
                    if (line.size == 'l') {
                        emitAbs32(n);
                    } else {
                        Value v = evalAbsolute(n, "a byte or word data value");
                        if (line.size == 'w') {
                            checkRange(v, -32768, 65535, "word value");
                            emit16(static_cast<uint16_t>(v.v));
                        } else {
                            checkRange(v, -128, 255, "byte value");
                            emit8(static_cast<uint8_t>(v.v));
                        }
                    }
                }
                return;
            case Line::Space: {
                Value v = eval(line.expr);
                if (!v.absolute() || !v.known || v.v < 0 || v.v > 0x100000) fail("'ds' needs a small absolute count");
                int unit = line.size == 'b' ? 1 : line.size == 'w' ? 2 : 4;
                for (int64_t k = 0; k < v.v * unit; k++) emit8(0);
                return;
            }
            case Line::Even:
                if (offset_ & 1) emit8(0);
                return;
            case Line::Instr:
                if (pc() & 1) fail("instruction at odd address " + hex(pc()) + " (use 'even' after odd-sized data)");
                encode(line.mnemonic, line.size, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({pc(), line.debugLine});
                return;
        }
    }

    void defineLabel(const std::string &name, uint32_t addr) {
        if (stage_ == 1) {
            if (labels_.count(name) && !equates_.count(name)) fail("label '" + name + "' is defined more than once");
        }
        labels_[name] = addr;
    }

    static std::string hex(uint32_t v) {
        std::ostringstream o;
        o << "0x" << std::hex << v;
        return o.str();
    }

    // --- expression evaluation ---

    Value eval(const NodeP &n) {
        Value r;
        switch (n->kind) {
            case Node::Num:
                r.v = n->num;
                return r;
            case Node::Sym: {
                if (regIndex(n->sym) >= 0 || toLower(n->sym) == "pc") {
                    fail("register '" + n->sym + "' can't be used in an expression");
                }
                auto it = labels_.find(n->sym);
                if (it != labels_.end()) {
                    r.v = static_cast<int64_t>(it->second);
                    if (allowExternal_ && !equates_.count(n->sym)) r.local = 1;
                    return r;
                }
                if (stage_ == 2) {
                    if (!allowExternal_) fail("undefined symbol '" + n->sym + "'");
                    r.ext = n->sym;
                    r.extSign = 1;
                    return r;
                }
                r.known = false;
                return r;
            }
            case Node::Unary: {
                Value a = eval(n->a);
                if (n->op == '+') return a;
                if (n->op == '-') {
                    a.v = -a.v;
                    a.local = -a.local;
                    a.extSign = -a.extSign;
                    return a;
                }
                requireAbsolute(a, "'~'");
                a.v = ~a.v & 0xFFFFFFFFll;
                return a;
            }
            case Node::Binary: {
                Value a = eval(n->a);
                Value b = eval(n->b);
                r.known = a.known && b.known;
                if (n->op == '+' || n->op == '-') {
                    int s = n->op == '+' ? 1 : -1;
                    r.v = a.v + s * b.v;
                    r.local = a.local + s * b.local;
                    if (a.extSign && b.extSign) {
                        if (a.ext == b.ext && a.extSign + s * b.extSign == 0) return r;
                        fail("an expression can reference at most one external symbol");
                    }
                    r.ext = a.extSign ? a.ext : b.ext;
                    r.extSign = a.extSign ? a.extSign : s * b.extSign;
                    return r;
                }
                requireAbsolute(a, std::string("'") + n->op + "'");
                requireAbsolute(b, std::string("'") + n->op + "'");
                switch (n->op) {
                    case '*': r.v = a.v * b.v; break;
                    case '/':
                    case '%':
                        if (b.v == 0) {
                            if (r.known) fail("division by zero in an expression");
                            r.v = 0;
                        } else {
                            r.v = n->op == '/' ? a.v / b.v : a.v % b.v;
                        }
                        break;
                    case '&': r.v = a.v & b.v; break;
                    case '|': r.v = a.v | b.v; break;
                    case '^': r.v = a.v ^ b.v; break;
                    case '<': r.v = (b.v >= 0 && b.v < 64) ? static_cast<int64_t>(static_cast<uint64_t>(a.v) << b.v) : 0; break;
                    case '>': r.v = (b.v >= 0 && b.v < 64) ? (a.v >> b.v) : 0; break;
                    default: fail("internal: unknown operator");
                }
                return r;
            }
        }
        fail("internal: unhandled expression node");
    }

    void requireAbsolute(const Value &v, const std::string &what) {
        if (!v.absolute() && stage_ == 2) fail("operator " + what + " needs absolute operands");
    }

    // An expression used where no relocation can be recorded (a 16-/8-bit field): it has to be
    // a plain number once assembled.
    Value evalAbsolute(const NodeP &n, const std::string &what) {
        Value v = eval(n);
        if (stage_ == 2 && !v.absolute()) {
            if (v.extSign) fail(what + " can't refer to external symbol '" + v.ext + "'");
            fail(what + " can't hold a relocatable address");
        }
        return v;
    }

    void checkRange(const Value &v, int64_t lo, int64_t hi, const std::string &what) {
        if (stage_ != 2) return;
        if (v.v < lo || v.v > hi) {
            fail(what + " " + std::to_string(v.v) + " out of range " + std::to_string(lo) + ".." + std::to_string(hi));
        }
    }

    // --- emission ---

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }
    void emit16(uint16_t w) {
        bytes_.push_back(static_cast<uint8_t>(w >> 8));
        bytes_.push_back(static_cast<uint8_t>(w & 0xFF));
        offset_ += 2;
    }
    void emit32(uint32_t v) {
        emit16(static_cast<uint16_t>(v >> 16));
        emit16(static_cast<uint16_t>(v & 0xFFFF));
    }
    // A 32-bit field: the one place a relocation is ever recorded.
    void emitAbs32(const NodeP &n) {
        Value v = eval(n);
        if (stage_ == 2 && allowExternal_ && !v.absolute()) {
            if (v.extSign) {
                if (v.local != 0 || v.extSign != 1) fail("external symbol '" + v.ext + "' can only be added to a constant");
                relocations_.push_back({offset_, v.ext});
            } else if (v.local == 1) {
                relocations_.push_back({offset_, ".."});
            } else {
                fail("expression isn't a single address plus a constant");
            }
        }
        emit32(static_cast<uint32_t>(v.v));
    }

    // --- operands ---

    static uint16_t eaField(const Operand &op) {
        switch (op.kind) {
            case Operand::Dn: return static_cast<uint16_t>(op.reg);
            case Operand::An: return static_cast<uint16_t>(0x08 | op.reg);
            case Operand::Ind: return static_cast<uint16_t>(0x10 | op.reg);
            case Operand::PostInc: return static_cast<uint16_t>(0x18 | op.reg);
            case Operand::PreDec: return static_cast<uint16_t>(0x20 | op.reg);
            case Operand::Disp: return static_cast<uint16_t>(0x28 | op.reg);
            case Operand::Index: return static_cast<uint16_t>(0x30 | op.reg);
            case Operand::AbsW: return 0x38;
            case Operand::AbsL: return 0x39;
            case Operand::PCDisp: return 0x3A;
            case Operand::PCIndex: return 0x3B;
            case Operand::Imm: return 0x3C;
            default: fail("internal: operand has no effective-address encoding");
        }
    }

    // Emits `op`'s extension words at the current position. `size` is the operation size, used
    // only for an immediate.
    void emitExt(const Operand &op, char size) {
        switch (op.kind) {
            case Operand::Disp: {
                Value v = evalAbsolute(op.expr, "a displacement");
                checkRange(v, -32768, 32767, "displacement");
                emit16(static_cast<uint16_t>(v.v));
                return;
            }
            case Operand::Index: {
                Value v = evalAbsolute(op.expr, "a displacement");
                checkRange(v, -128, 127, "8-bit index displacement");
                emit16(briefExt(op, v.v));
                return;
            }
            case Operand::AbsW: {
                Value v = evalAbsolute(op.expr, "an absolute short address");
                if (stage_ == 2 && !(v.v >= -32768 && v.v <= 32767) && !(v.v >= 0xFFFF8000ll && v.v <= 0xFFFFFFFFll)) {
                    fail("absolute short address " + hex(static_cast<uint32_t>(v.v)) +
                         " isn't reachable by a sign-extended 16-bit address");
                }
                emit16(static_cast<uint16_t>(v.v));
                return;
            }
            case Operand::AbsL:
                emitAbs32(op.expr);
                return;
            case Operand::PCDisp: {
                int64_t d = pcDisp(op);
                checkRangeRaw(d, -32768, 32767, "pc-relative displacement");
                emit16(static_cast<uint16_t>(d));
                return;
            }
            case Operand::PCIndex: {
                int64_t d = pcDisp(op);
                checkRangeRaw(d, -128, 127, "pc-relative index displacement");
                emit16(briefExt(op, d));
                return;
            }
            case Operand::Imm:
                emitImmediate(op, size);
                return;
            default:
                return;
        }
    }

    void checkRangeRaw(int64_t v, int64_t lo, int64_t hi, const std::string &what) {
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail(what + " " + std::to_string(v) + " out of range " + std::to_string(lo) + ".." + std::to_string(hi));
        }
    }

    static uint16_t briefExt(const Operand &op, int64_t disp) {
        return static_cast<uint16_t>((op.idxIsA ? 0x8000 : 0) | (op.idxReg << 12) | (op.idxLong ? 0x0800 : 0) |
                                     (static_cast<uint16_t>(disp) & 0xFF));
    }

    // PC-relative displacements are relative to the extension word's own address.
    int64_t pcDisp(const Operand &op) {
        if (op.pcLiteral) return evalAbsolute(op.expr, "a pc-relative displacement").v;
        Value v = eval(op.expr);
        if (stage_ == 2 && v.extSign) fail("pc-relative reference to external symbol '" + v.ext + "' can't be relocated");
        if (stage_ == 2 && allowExternal_ && v.local != 1) fail("pc-relative target must be a label in this file");
        return v.v - static_cast<int64_t>(pc());
    }

    void emitImmediate(const Operand &op, char size) {
        if (size == 'l') {
            emitAbs32(op.expr);
            return;
        }
        Value v = evalAbsolute(op.expr, size == 'b' ? "a byte immediate" : "a word immediate");
        if (size == 'b') {
            checkRange(v, -128, 255, "byte immediate");
            emit16(static_cast<uint16_t>(v.v & 0xFF));
        } else {
            checkRange(v, -32768, 65535, "word immediate");
            emit16(static_cast<uint16_t>(v.v));
        }
    }

    // --- operand checks ---

    std::string mn_;  // current mnemonic as written, for messages

    void count(const std::vector<Operand> &ops, size_t n) {
        if (ops.size() != n) {
            fail("'" + mn_ + "' takes " + (n == 0 ? std::string("no operands") : n == 1 ? std::string("one operand")
                                                                                       : std::to_string(n) + " operands") +
                 ", got " + std::to_string(ops.size()));
        }
    }
    void allow(const Operand &op, uint32_t modes, const char *role) {
        if (!(modeBit(op) & modes)) fail("'" + mn_ + "' can't use " + modeName(op) + " ('" + op.text + "') as its " + role);
    }
    int dreg(const Operand &op, const char *role) {
        if (op.kind != Operand::Dn) fail("'" + mn_ + "' needs a data register as its " + role + ", not '" + op.text + "'");
        return op.reg;
    }
    int areg(const Operand &op, const char *role) {
        if (op.kind != Operand::An) fail("'" + mn_ + "' needs an address register as its " + role + ", not '" + op.text + "'");
        return op.reg;
    }
    // Resolves the size suffix: `def` when none was written, and an error for one not in `allowed`.
    char sizeOf(char written, char def, const char *allowed) {
        char s = written ? written : def;
        if (!std::char_traits<char>::find(allowed, std::char_traits<char>::length(allowed), s)) {
            if (written == 'l' && (mn_.rfind("mul", 0) == 0 || mn_.rfind("div", 0) == 0 || mn_ == "chk" || mn_ == "link")) {
                fail("'" + mn_ + ".l' is a 68020 instruction");
            }
            fail("'" + mn_ + "' can't take a ." + std::string(1, written) + " size");
        }
        return s;
    }
    static uint16_t sizeBits(char s) { return s == 'b' ? 0x0000 : s == 'w' ? 0x0040 : 0x0080; }
    int64_t immValue(const Operand &op, int64_t lo, int64_t hi, const char *what) {
        if (op.kind != Operand::Imm) fail("'" + mn_ + "' needs an immediate " + what + ", not '" + op.text + "'");
        Value v = evalAbsolute(op.expr, std::string(what));
        checkRange(v, lo, hi, what);
        return v.v;
    }

    void emitEA(uint16_t opword, const Operand &ea, char size) {
        emit16(static_cast<uint16_t>(opword | eaField(ea)));
        emitExt(ea, size);
    }

    // --- instruction encoders ---

    void encode(const std::string &m, char sz, const std::vector<Operand> &ops) {
        mn_ = m;
        if (sz == 's' && m[0] != 'b') fail("'" + m + "' can't take a .s size");

        static const std::unordered_map<std::string, uint16_t> noOperand = {
            {"nop", 0x4E71}, {"rts", 0x4E75}, {"rte", 0x4E73}, {"rtr", 0x4E77},
            {"reset", 0x4E70}, {"trapv", 0x4E76}, {"illegal", 0x4AFC},
        };
        if (auto it = noOperand.find(m); it != noOperand.end()) {
            if (sz) fail("'" + m + "' takes no size suffix");
            count(ops, 0);
            emit16(it->second);
            return;
        }

        if (m == "move") return encodeMove(sz, ops);
        if (m == "movea") return encodeMovea(sz, ops);
        if (m == "moveq") return encodeMoveq(sz, ops);
        if (m == "movem") return encodeMovem(sz, ops);
        if (m == "movep") return encodeMovep(sz, ops);
        if (m == "lea" || m == "pea") return encodeLeaPea(m, sz, ops);
        if (m == "exg") return encodeExg(sz, ops);
        if (m == "swap") {
            sizeOf(sz, 'w', "w");
            count(ops, 1);
            emit16(static_cast<uint16_t>(0x4840 | dreg(ops[0], "operand")));
            return;
        }
        if (m == "ext") {
            char s = sizeOf(sz, 'w', "wl");
            count(ops, 1);
            emit16(static_cast<uint16_t>((s == 'w' ? 0x4880 : 0x48C0) | dreg(ops[0], "operand")));
            return;
        }
        if (m == "link") {
            sizeOf(sz, 'w', "w");
            count(ops, 2);
            int a = areg(ops[0], "first operand");
            int64_t d = immValue(ops[1], -32768, 32767, "displacement");
            emit16(static_cast<uint16_t>(0x4E50 | a));
            emit16(static_cast<uint16_t>(d));
            return;
        }
        if (m == "unlk") {
            if (sz) fail("'unlk' takes no size suffix");
            count(ops, 1);
            emit16(static_cast<uint16_t>(0x4E58 | areg(ops[0], "operand")));
            return;
        }
        if (m == "trap") {
            if (sz) fail("'trap' takes no size suffix");
            count(ops, 1);
            emit16(static_cast<uint16_t>(0x4E40 | immValue(ops[0], 0, 15, "trap vector")));
            return;
        }
        if (m == "stop") {
            if (sz) fail("'stop' takes no size suffix");
            count(ops, 1);
            int64_t v = immValue(ops[0], 0, 65535, "status word");
            emit16(0x4E72);
            emit16(static_cast<uint16_t>(v));
            return;
        }
        if (m == "jmp" || m == "jsr") {
            if (sz) fail("'" + m + "' takes no size suffix");
            count(ops, 1);
            allow(ops[0], M_CTRL, "target");
            emitEA(m == "jmp" ? 0x4EC0 : 0x4E80, ops[0], 'l');
            return;
        }
        if (m == "chk") {
            sizeOf(sz, 'w', "w");
            count(ops, 2);
            int d = dreg(ops[1], "destination");
            allow(ops[0], M_DATA, "bound");
            emitEA(static_cast<uint16_t>(0x4180 | (d << 9)), ops[0], 'w');
            return;
        }
        if (m == "muls" || m == "mulu" || m == "divs" || m == "divu") {
            sizeOf(sz, 'w', "w");
            count(ops, 2);
            int d = dreg(ops[1], "destination");
            allow(ops[0], M_DATA, "source");
            uint16_t base = (m[0] == 'm' ? 0xC000 : 0x8000) | (m[3] == 's' ? 0x01C0 : 0x00C0);
            emitEA(static_cast<uint16_t>(base | (d << 9)), ops[0], 'w');
            return;
        }
        if (m == "abcd" || m == "sbcd") {
            sizeOf(sz, 'b', "b");
            return encodeXForm(m == "abcd" ? 0xC100 : 0x8100, 0, ops);
        }
        if (m == "addx" || m == "subx") {
            char s = sizeOf(sz, 'w', "bwl");
            return encodeXForm(m == "addx" ? 0xD100 : 0x9100, sizeBits(s), ops);
        }
        if (m == "nbcd" || m == "tas") {
            sizeOf(sz, 'b', "b");
            count(ops, 1);
            allow(ops[0], M_DALT, "operand");
            emitEA(m == "nbcd" ? 0x4800 : 0x4AC0, ops[0], 'b');
            return;
        }
        static const std::unordered_map<std::string, uint16_t> unary = {
            {"negx", 0x4000}, {"clr", 0x4200}, {"neg", 0x4400}, {"not", 0x4600}, {"tst", 0x4A00},
        };
        if (auto it = unary.find(m); it != unary.end()) {
            char s = sizeOf(sz, 'w', "bwl");
            count(ops, 1);
            allow(ops[0], M_DALT, "operand");
            emitEA(static_cast<uint16_t>(it->second | sizeBits(s)), ops[0], s);
            return;
        }
        if (m == "add" || m == "sub") return encodeAddSub(m, sz, ops);
        if (m == "adda" || m == "suba" || m == "cmpa") {
            char s = sizeOf(sz, 'w', "wl");
            count(ops, 2);
            return encodeAddrArith(m == "adda" ? 0xD000 : m == "suba" ? 0x9000 : 0xB000, s, ops);
        }
        if (m == "and" || m == "or") return encodeAndOr(m, sz, ops);
        if (m == "eor") return encodeEor(sz, ops);
        if (m == "cmp") return encodeCmp(sz, ops);
        if (m == "cmpm") {
            char s = sizeOf(sz, 'w', "bwl");
            count(ops, 2);
            if (ops[0].kind != Operand::PostInc || ops[1].kind != Operand::PostInc) {
                fail("'cmpm' needs (Ay)+,(Ax)+ operands");
            }
            emit16(static_cast<uint16_t>(0xB108 | (ops[1].reg << 9) | sizeBits(s) | ops[0].reg));
            return;
        }
        static const std::unordered_map<std::string, uint16_t> immForms = {
            {"ori", 0x0000}, {"andi", 0x0200}, {"subi", 0x0400}, {"addi", 0x0600}, {"eori", 0x0A00}, {"cmpi", 0x0C00},
        };
        if (auto it = immForms.find(m); it != immForms.end()) {
            count(ops, 2);
            if (ops[0].kind != Operand::Imm) fail("'" + m + "' needs an immediate source, not '" + ops[0].text + "'");
            return encodeImmForm(it->second, sz, ops[0], ops[1]);
        }
        if (m == "addq" || m == "subq") {
            char s = sizeOf(sz, 'w', "bwl");
            count(ops, 2);
            int64_t v = immValue(ops[0], 1, 8, "quick value");
            allow(ops[1], M_ALT, "destination");
            if (ops[1].kind == Operand::An && s == 'b') fail("'" + m + ".b' can't target an address register");
            emitEA(static_cast<uint16_t>((m == "addq" ? 0x5000 : 0x5100) | ((v & 7) << 9) | sizeBits(s)), ops[1], s);
            return;
        }
        static const std::unordered_map<std::string, int> shiftTypes = {
            {"asr", 0}, {"asl", 0x100}, {"lsr", 1}, {"lsl", 0x101}, {"roxr", 2}, {"roxl", 0x102}, {"ror", 3}, {"rol", 0x103},
        };
        if (auto it = shiftTypes.find(m); it != shiftTypes.end()) return encodeShift(it->second, sz, ops);
        static const std::unordered_map<std::string, int> bitOps = {{"btst", 0}, {"bchg", 1}, {"bclr", 2}, {"bset", 3}};
        if (auto it = bitOps.find(m); it != bitOps.end()) return encodeBit(it->second, sz, ops);

        const auto &cc = conditionCodes();
        if (m == "bra" || m == "bsr") return encodeBranch(m == "bra" ? 0 : 1, sz, ops);
        if (m.size() > 1 && m[0] == 'b') {
            auto it = cc.find(m.substr(1));
            if (it != cc.end() && it->second >= 2) return encodeBranch(it->second, sz, ops);
        }
        if (m == "dbra") return encodeDbcc(1, sz, ops);
        if (m.size() > 2 && m[0] == 'd' && m[1] == 'b') {
            auto it = cc.find(m.substr(2));
            if (it != cc.end()) return encodeDbcc(it->second, sz, ops);
        }
        if (m.size() > 1 && m[0] == 's') {
            auto it = cc.find(m.substr(1));
            if (it != cc.end()) {
                sizeOf(sz, 'b', "b");
                count(ops, 1);
                allow(ops[0], M_DALT, "operand");
                emitEA(static_cast<uint16_t>(0x50C0 | (it->second << 8)), ops[0], 'b');
                return;
            }
        }
        if (m == "rtd" || m == "bkpt" || m == "movec" || m == "moves") {
            if (cpu_ != M68kCpu::M68010) fail("'" + m + "' is a 68010 instruction, not part of the 68000");
            if (m == "rtd") return encodeRtd(sz, ops);
            if (m == "bkpt") return encodeBkpt(sz, ops);
            if (m == "movec") return encodeMovec(sz, ops);
            return encodeMoves(sz, ops);
        }
        if (auto it = laterCpuMnemonics().find(m); it != laterCpuMnemonics().end() && !it->second.empty()) {
            fail("'" + m + "' is " + it->second + " instruction, not part of the 68000");
        }
        fail("unknown instruction '" + m + "'");
    }

    // RTD #<disp16> (68010): 0x4E74 followed by the 16-bit signed displacement word, verbatim
    // (not a byte count or anything else encoded) - confirmed against GNU as's m68k output.
    void encodeRtd(char sz, const std::vector<Operand> &ops) {
        if (sz) fail("'rtd' takes no size suffix");
        count(ops, 1);
        int64_t d = immValue(ops[0], -32768, 32767, "displacement");
        emit16(0x4E74);
        emit16(static_cast<uint16_t>(d));
    }

    // BKPT #<0..7> (68010): 0x4848 | vector - confirmed against GNU as's m68k output.
    void encodeBkpt(char sz, const std::vector<Operand> &ops) {
        if (sz) fail("'bkpt' takes no size suffix");
        count(ops, 1);
        int64_t v = immValue(ops[0], 0, 7, "breakpoint vector");
        emit16(static_cast<uint16_t>(0x4848 | v));
    }

    // Maps a control-register operand to MOVEC's extension-word control-register code
    // (SFC=0x000, DFC=0x001, USP=0x800, VBR=0x801), confirmed against GNU as's m68k output.
    static int controlRegCode(const Operand &op) {
        switch (op.kind) {
            case Operand::SFC: return 0x000;
            case Operand::DFC: return 0x001;
            case Operand::USP: return 0x800;
            case Operand::VBR: return 0x801;
            default: return -1;
        }
    }

    // MOVEC Rc,Rn / Rn,Rc (68010): opcode 0x4E7A for Rc->Rn, 0x4E7B for Rn->Rc. Extension word:
    // bit15 selects Dn(0)/An(1), bits14-12 the register number, bits11-0 the control-register
    // code from controlRegCode(). Confirmed against GNU as's m68k output.
    void encodeMovec(char sz, const std::vector<Operand> &ops) {
        if (sz) fail("'movec' takes no size suffix");
        count(ops, 2);
        int ctrlSrc = controlRegCode(ops[0]);
        int ctrlDst = controlRegCode(ops[1]);
        if (ctrlSrc >= 0) {
            if (ops[1].kind != Operand::Dn && ops[1].kind != Operand::An) {
                fail("'movec' needs a data or address register as its destination, not '" + ops[1].text + "'");
            }
            uint16_t reg = static_cast<uint16_t>((ops[1].kind == Operand::An ? 0x8000 : 0) | (ops[1].reg << 12));
            emit16(0x4E7A);
            emit16(static_cast<uint16_t>(reg | ctrlSrc));
            return;
        }
        if (ctrlDst >= 0) {
            if (ops[0].kind != Operand::Dn && ops[0].kind != Operand::An) {
                fail("'movec' needs a data or address register as its source, not '" + ops[0].text + "'");
            }
            uint16_t reg = static_cast<uint16_t>((ops[0].kind == Operand::An ? 0x8000 : 0) | (ops[0].reg << 12));
            emit16(0x4E7B);
            emit16(static_cast<uint16_t>(reg | ctrlDst));
            return;
        }
        fail("'movec' needs SFC, DFC, USP or VBR as one of its operands, not '" + ops[0].text + "'/'" + ops[1].text + "'");
    }

    // MOVES <ea>,Rn / Rn,<ea> (68010): first word 0x0E00 | size<<6 | the memory operand's own ea
    // field; extension word: bit15 Dn(0)/An(1), bits14-12 register number, bit11 direction
    // (1 = Rn,<ea> register-to-memory; 0 = <ea>,Rn memory-to-register). Confirmed against GNU
    // as's m68k output.
    void encodeMoves(char sz, const std::vector<Operand> &ops) {
        char s = sizeOf(sz, 'w', "bwl");
        count(ops, 2);
        const Operand &src = ops[0];
        const Operand &dst = ops[1];
        bool srcIsReg = src.kind == Operand::Dn || src.kind == Operand::An;
        bool dstIsReg = dst.kind == Operand::Dn || dst.kind == Operand::An;
        if (srcIsReg == dstIsReg) fail("'moves' needs one register and one memory operand");
        const Operand &reg = srcIsReg ? src : dst;
        const Operand &mem = srcIsReg ? dst : src;
        allow(mem, M_MALT, srcIsReg ? "destination" : "source");
        uint16_t ext = static_cast<uint16_t>((reg.kind == Operand::An ? 0x8000 : 0) | (reg.reg << 12) |
                                              (srcIsReg ? 0x0800 : 0));
        emit16(static_cast<uint16_t>(0x0E00 | sizeBits(s) | eaField(mem)));
        emit16(ext);
        emitExt(mem, s);
    }

    void encodeMove(char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        const Operand &src = ops[0];
        const Operand &dst = ops[1];
        if (dst.kind == Operand::CCR || dst.kind == Operand::SR) {
            sizeOf(sz, 'w', "w");
            allow(src, M_DATA, "source");
            emitEA(dst.kind == Operand::CCR ? 0x44C0 : 0x46C0, src, 'w');
            return;
        }
        if (src.kind == Operand::SR) {
            sizeOf(sz, 'w', "w");
            allow(dst, M_DALT, "destination");
            emitEA(0x40C0, dst, 'w');
            return;
        }
        if (src.kind == Operand::CCR) {
            if (cpu_ != M68kCpu::M68010) fail("'move from ccr' is a 68010 instruction, not part of the 68000");
            sizeOf(sz, 'w', "w");
            allow(dst, M_DALT, "destination");
            emitEA(0x42C0, dst, 'w');
            return;
        }
        if (src.kind == Operand::USP || dst.kind == Operand::USP) {
            sizeOf(sz, 'l', "l");
            if (src.kind == Operand::USP) {
                emit16(static_cast<uint16_t>(0x4E68 | areg(dst, "destination")));
            } else {
                emit16(static_cast<uint16_t>(0x4E60 | areg(src, "source")));
            }
            return;
        }
        if (dst.kind == Operand::An) return encodeMovea(sz, ops);
        char s = sizeOf(sz, 'w', "bwl");
        allow(src, M_ALL, "source");
        allow(dst, M_DALT, "destination");
        if (src.kind == Operand::An && s == 'b') fail("'move.b' can't read an address register");
        uint16_t sizeField = s == 'b' ? 0x1000 : s == 'w' ? 0x3000 : 0x2000;
        uint16_t d = eaField(dst);
        uint16_t destBits = static_cast<uint16_t>(((d & 7) << 9) | ((d >> 3) << 6));
        emit16(static_cast<uint16_t>(sizeField | destBits | eaField(src)));
        emitExt(src, s);
        emitExt(dst, s);
    }

    void encodeMovea(char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        char s = sizeOf(sz, 'w', "wl");
        allow(ops[0], M_ALL, "source");
        int a = areg(ops[1], "destination");
        emitEA(static_cast<uint16_t>((s == 'w' ? 0x3040 : 0x2040) | (a << 9)), ops[0], s);
    }

    void encodeMoveq(char sz, const std::vector<Operand> &ops) {
        sizeOf(sz, 'l', "l");
        count(ops, 2);
        int64_t v = immValue(ops[0], -128, 127, "moveq value");
        int d = dreg(ops[1], "destination");
        emit16(static_cast<uint16_t>(0x7000 | (d << 9) | (v & 0xFF)));
    }

    void encodeMovem(char sz, const std::vector<Operand> &ops) {
        char s = sizeOf(sz, 'w', "wl");
        count(ops, 2);
        auto maskOf = [&](const Operand &op) -> int {
            if (op.kind == Operand::RegList) return op.mask;
            if (op.kind == Operand::Dn) return 1 << op.reg;
            if (op.kind == Operand::An) return 1 << (op.reg + 8);
            return -1;
        };
        uint16_t sizeBit = s == 'l' ? 0x0040 : 0;
        int toMem = maskOf(ops[0]);
        int fromMem = maskOf(ops[1]);
        if (toMem >= 0 && fromMem < 0) {
            allow(ops[1], M_CALT | M_PRE, "destination");
            uint16_t mask = static_cast<uint16_t>(toMem);
            if (ops[1].kind == Operand::PreDec) {
                uint16_t rev = 0;
                for (int i = 0; i < 16; i++) {
                    if (mask & (1 << i)) rev = static_cast<uint16_t>(rev | (1 << (15 - i)));
                }
                mask = rev;
            }
            emit16(static_cast<uint16_t>(0x4880 | sizeBit | eaField(ops[1])));
            emit16(mask);
            emitExt(ops[1], s);
            return;
        }
        if (fromMem >= 0 && toMem < 0) {
            allow(ops[0], M_CTRL | M_POST, "source");
            emit16(static_cast<uint16_t>(0x4C80 | sizeBit | eaField(ops[0])));
            emit16(static_cast<uint16_t>(fromMem));
            emitExt(ops[0], s);
            return;
        }
        fail("'movem' needs a register list and a memory operand");
    }

    void encodeMovep(char sz, const std::vector<Operand> &ops) {
        char s = sizeOf(sz, 'w', "wl");
        count(ops, 2);
        auto memOf = [&](const Operand &op) -> bool { return op.kind == Operand::Disp || op.kind == Operand::Ind; };
        uint16_t opmode;
        int d, a;
        const Operand *mem;
        if (ops[0].kind == Operand::Dn && memOf(ops[1])) {
            opmode = s == 'w' ? 6 : 7;
            d = ops[0].reg;
            mem = &ops[1];
        } else if (memOf(ops[0]) && ops[1].kind == Operand::Dn) {
            opmode = s == 'w' ? 4 : 5;
            d = ops[1].reg;
            mem = &ops[0];
        } else {
            fail("'movep' needs a data register and a d16(An) operand");
        }
        a = mem->reg;
        emit16(static_cast<uint16_t>(0x0008 | (d << 9) | (opmode << 6) | a));
        if (mem->kind == Operand::Ind) {
            emit16(0);
        } else {
            emitExt(*mem, 'w');
        }
    }

    void encodeLeaPea(const std::string &m, char sz, const std::vector<Operand> &ops) {
        sizeOf(sz, 'l', "l");
        if (m == "lea") {
            count(ops, 2);
            allow(ops[0], M_CTRL, "source");
            int a = areg(ops[1], "destination");
            emitEA(static_cast<uint16_t>(0x41C0 | (a << 9)), ops[0], 'l');
        } else {
            count(ops, 1);
            allow(ops[0], M_CTRL, "operand");
            emitEA(0x4840, ops[0], 'l');
        }
    }

    void encodeExg(char sz, const std::vector<Operand> &ops) {
        sizeOf(sz, 'l', "l");
        count(ops, 2);
        const Operand &x = ops[0];
        const Operand &y = ops[1];
        auto isReg = [](const Operand &o) { return o.kind == Operand::Dn || o.kind == Operand::An; };
        if (!isReg(x) || !isReg(y)) fail("'exg' needs two registers");
        if (x.kind == Operand::Dn && y.kind == Operand::Dn) {
            emit16(static_cast<uint16_t>(0xC140 | (x.reg << 9) | y.reg));
        } else if (x.kind == Operand::An && y.kind == Operand::An) {
            emit16(static_cast<uint16_t>(0xC148 | (x.reg << 9) | y.reg));
        } else {
            const Operand &d = x.kind == Operand::Dn ? x : y;
            const Operand &a = x.kind == Operand::An ? x : y;
            emit16(static_cast<uint16_t>(0xC188 | (d.reg << 9) | a.reg));
        }
    }

    // ABCD/SBCD/ADDX/SUBX: Dy,Dx or -(Ay),-(Ax).
    void encodeXForm(uint16_t base, uint16_t sizeField, const std::vector<Operand> &ops) {
        count(ops, 2);
        if (ops[0].kind == Operand::Dn && ops[1].kind == Operand::Dn) {
            emit16(static_cast<uint16_t>(base | sizeField | (ops[1].reg << 9) | ops[0].reg));
        } else if (ops[0].kind == Operand::PreDec && ops[1].kind == Operand::PreDec) {
            emit16(static_cast<uint16_t>(base | sizeField | 0x0008 | (ops[1].reg << 9) | ops[0].reg));
        } else {
            fail("'" + mn_ + "' needs Dy,Dx or -(Ay),-(Ax) operands");
        }
    }

    // ORI/ANDI/SUBI/ADDI/EORI/CMPI #imm,<ea>, plus the ORI/ANDI/EORI to CCR/SR forms.
    void encodeImmForm(uint16_t base, char sz, const Operand &imm, const Operand &dst) {
        bool logical = base == 0x0000 || base == 0x0200 || base == 0x0A00;
        if (dst.kind == Operand::CCR || dst.kind == Operand::SR) {
            if (!logical) fail("'" + mn_ + "' can't target " + modeName(dst));
            char s = sizeOf(sz, dst.kind == Operand::CCR ? 'b' : 'w', dst.kind == Operand::CCR ? "b" : "w");
            emit16(static_cast<uint16_t>(base | (dst.kind == Operand::CCR ? 0x003C : 0x007C)));
            emitImmediate(imm, s);
            return;
        }
        char s = sizeOf(sz, 'w', "bwl");
        allow(dst, M_DALT, "destination");
        emit16(static_cast<uint16_t>(base | sizeBits(s) | eaField(dst)));
        emitImmediate(imm, s);
        emitExt(dst, s);
    }

    void encodeAddrArith(uint16_t base, char s, const std::vector<Operand> &ops) {
        allow(ops[0], M_ALL, "source");
        int a = areg(ops[1], "destination");
        emitEA(static_cast<uint16_t>(base | (a << 9) | (s == 'w' ? 0x00C0 : 0x01C0)), ops[0], s);
    }

    void encodeAddSub(const std::string &m, char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        uint16_t base = m == "add" ? 0xD000 : 0x9000;
        if (ops[1].kind == Operand::An) return encodeAddrArith(base, sizeOf(sz, 'w', "wl"), ops);
        if (ops[0].kind == Operand::Imm) return encodeImmForm(m == "add" ? 0x0600 : 0x0400, sz, ops[0], ops[1]);
        char s = sizeOf(sz, 'w', "bwl");
        if (ops[1].kind == Operand::Dn) {
            allow(ops[0], M_ALL, "source");
            if (ops[0].kind == Operand::An && s == 'b') fail("'" + m + ".b' can't read an address register");
            emitEA(static_cast<uint16_t>(base | (ops[1].reg << 9) | sizeBits(s)), ops[0], s);
            return;
        }
        if (ops[0].kind == Operand::Dn) {
            allow(ops[1], M_MALT, "destination");
            emitEA(static_cast<uint16_t>(base | (ops[0].reg << 9) | 0x0100 | sizeBits(s)), ops[1], s);
            return;
        }
        fail("'" + m + "' needs a data register on one side (or use an immediate source)");
    }

    void encodeAndOr(const std::string &m, char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        uint16_t base = m == "and" ? 0xC000 : 0x8000;
        if (ops[0].kind == Operand::Imm) return encodeImmForm(m == "and" ? 0x0200 : 0x0000, sz, ops[0], ops[1]);
        char s = sizeOf(sz, 'w', "bwl");
        if (ops[1].kind == Operand::Dn) {
            allow(ops[0], M_DATA, "source");
            emitEA(static_cast<uint16_t>(base | (ops[1].reg << 9) | sizeBits(s)), ops[0], s);
            return;
        }
        if (ops[0].kind == Operand::Dn) {
            allow(ops[1], M_MALT, "destination");
            emitEA(static_cast<uint16_t>(base | (ops[0].reg << 9) | 0x0100 | sizeBits(s)), ops[1], s);
            return;
        }
        if (ops[1].kind == Operand::An || ops[0].kind == Operand::An) fail("'" + m + "' can't use an address register");
        fail("'" + m + "' needs a data register on one side (or use an immediate source)");
    }

    void encodeEor(char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        if (ops[0].kind == Operand::Imm) return encodeImmForm(0x0A00, sz, ops[0], ops[1]);
        char s = sizeOf(sz, 'w', "bwl");
        int d = dreg(ops[0], "source");
        allow(ops[1], M_DALT, "destination");
        emitEA(static_cast<uint16_t>(0xB100 | (d << 9) | sizeBits(s)), ops[1], s);
    }

    void encodeCmp(char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        if (ops[1].kind == Operand::An) return encodeAddrArith(0xB000, sizeOf(sz, 'w', "wl"), ops);
        if (ops[0].kind == Operand::Imm) return encodeImmForm(0x0C00, sz, ops[0], ops[1]);
        char s = sizeOf(sz, 'w', "bwl");
        if (ops[0].kind == Operand::PostInc && ops[1].kind == Operand::PostInc) {
            emit16(static_cast<uint16_t>(0xB108 | (ops[1].reg << 9) | sizeBits(s) | ops[0].reg));
            return;
        }
        int d = dreg(ops[1], "destination");
        allow(ops[0], M_ALL, "source");
        if (ops[0].kind == Operand::An && s == 'b') fail("'cmp.b' can't read an address register");
        emitEA(static_cast<uint16_t>(0xB000 | (d << 9) | sizeBits(s)), ops[0], s);
    }

    // `type` low bits: 0 AS, 1 LS, 2 ROX, 3 RO; 0x100 set for a left shift.
    void encodeShift(int type, char sz, const std::vector<Operand> &ops) {
        uint16_t dir = static_cast<uint16_t>(type & 0x100);
        uint16_t tt = static_cast<uint16_t>(type & 3);
        if (ops.size() == 1 && ops[0].kind != Operand::Dn) {
            sizeOf(sz, 'w', "w");
            allow(ops[0], M_MALT, "operand");
            emitEA(static_cast<uint16_t>(0xE0C0 | (tt << 9) | dir), ops[0], 'w');
            return;
        }
        char s = sizeOf(sz, 'w', "bwl");
        if (ops.size() == 1) {
            emit16(static_cast<uint16_t>(0xE000 | (1 << 9) | dir | sizeBits(s) | (tt << 3) | ops[0].reg));
            return;
        }
        count(ops, 2);
        int d = dreg(ops[1], "destination");
        if (ops[0].kind == Operand::Imm) {
            int64_t n = immValue(ops[0], 1, 8, "shift count");
            emit16(static_cast<uint16_t>(0xE000 | ((n & 7) << 9) | dir | sizeBits(s) | (tt << 3) | d));
            return;
        }
        if (ops[0].kind == Operand::Dn) {
            emit16(static_cast<uint16_t>(0xE020 | (ops[0].reg << 9) | dir | sizeBits(s) | (tt << 3) | d));
            return;
        }
        fail("'" + mn_ + "' needs an immediate or data-register shift count, not '" + ops[0].text + "'");
    }

    // `op`: 0 BTST, 1 BCHG, 2 BCLR, 3 BSET.
    void encodeBit(int op, char sz, const std::vector<Operand> &ops) {
        count(ops, 2);
        const Operand &ea = ops[1];
        bool reg = ea.kind == Operand::Dn;
        char s = sizeOf(sz, reg ? 'l' : 'b', reg ? "l" : "b");
        (void)s;
        uint16_t tt = static_cast<uint16_t>(op << 6);
        if (ops[0].kind == Operand::Dn) {
            allow(ea, op == 0 ? M_DATA : M_DALT, "destination");
            emitEA(static_cast<uint16_t>(0x0100 | (ops[0].reg << 9) | tt), ea, 'b');
            return;
        }
        if (ops[0].kind == Operand::Imm) {
            allow(ea, op == 0 ? (M_DATA & ~M_IMM) : M_DALT, "destination");
            int64_t n = immValue(ops[0], 0, reg ? 31 : 7, "bit number");
            emit16(static_cast<uint16_t>(0x0800 | tt | eaField(ea)));
            emit16(static_cast<uint16_t>(n));
            emitExt(ea, 'b');
            return;
        }
        fail("'" + mn_ + "' needs a data-register or immediate bit number, not '" + ops[0].text + "'");
    }

    // A branch target: a label, or an absolute address in raw mode.
    int64_t branchDisp(const Operand &target, uint32_t from) {
        if (target.kind != Operand::AbsL) fail("'" + mn_ + "' needs a label as its target, not '" + target.text + "'");
        Value v = eval(target.expr);
        if (stage_ == 2 && v.extSign) {
            fail("branch to external symbol '" + v.ext + "' can't be relocated (use jsr/jmp for a call into another file)");
        }
        if (stage_ == 2 && allowExternal_ && v.local != 1) fail("branch target must be a label in this file");
        return v.v - static_cast<int64_t>(from);
    }

    void encodeBranch(int cond, char sz, const std::vector<Operand> &ops) {
        if (sz == 'l') fail("'" + mn_ + ".l' (32-bit displacement) is a 68020 instruction");
        count(ops, 1);
        uint32_t from = pc() + 2;
        int64_t d = branchDisp(ops[0], from);
        uint16_t word = static_cast<uint16_t>(0x6000 | (cond << 8));
        if (sz == 's' || sz == 'b') {
            if (stage_ == 2) {
                if (d < -128 || d > 127) fail("short branch displacement " + std::to_string(d) + " out of range -128..127");
                if (d == 0) fail("a short branch can't target the very next instruction (displacement 0 selects the word form)");
            }
            emit16(static_cast<uint16_t>(word | (static_cast<uint16_t>(d) & 0xFF)));
            return;
        }
        checkRangeRaw(d, -32768, 32767, "branch displacement");
        emit16(word);
        emit16(static_cast<uint16_t>(d));
    }

    void encodeDbcc(int cond, char sz, const std::vector<Operand> &ops) {
        sizeOf(sz, 'w', "w");
        count(ops, 2);
        int d = dreg(ops[0], "counter");
        uint32_t from = pc() + 2;
        emit16(static_cast<uint16_t>(0x50C8 | (cond << 8) | d));
        int64_t disp = branchDisp(ops[1], from);
        checkRangeRaw(disp, -32768, 32767, "branch displacement");
        emit16(static_cast<uint16_t>(disp));
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
    M68kCpu cpu_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kM68kCoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    for (const auto &kv : a.labels()) {
        obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, kM68kRelocAbs32});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the codegen
// collects; labels() already holds final addresses for a whole-program compile.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                          const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_"
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

Assembler assembleText(const std::string &asmText, bool allowExternal, M68kCpu cpu) {
    try {
        std::vector<Line> lines = parseProgram(asmText);
        Assembler assembler(allowExternal, cpu);
        assembler.run(lines);
        return assembler;
    } catch (const AsmError &e) {
        throw std::runtime_error("M68kAssembler: " + e.msg);
    }
}

}  // namespace

std::string assembleM68k(const std::string &asmText, M68kCpu cpu) {
    Assembler assembler = assembleText(asmText, /*allowExternal=*/false, cpu);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleM68kDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal,
                                 M68kCpu cpu) {
    Assembler assembler = assembleText(asmText, allowExternal, cpu);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleM68kObject(const std::string &asmText, M68kCpu cpu) {
    return buildObjectFile(assembleText(asmText, /*allowExternal=*/true, cpu));
}

}  // namespace rcc
