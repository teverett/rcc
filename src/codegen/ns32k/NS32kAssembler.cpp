#include "NS32kAssembler.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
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

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '.'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.'; }

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
}

// `prefix` followed by a single digit 0-7 (r0-r7, f0-f7): that digit, else -1.
int numberedReg(const std::string &name, char prefix) {
    std::string l = toLower(trim(name));
    if (l.size() == 2 && l[0] == prefix && l[1] >= '0' && l[1] <= '7') return l[1] - '0';
    return -1;
}
int intReg(const std::string &name) { return numberedReg(name, 'r'); }
int floatReg(const std::string &name) { return numberedReg(name, 'f'); }

// Names that address a register or a mode, so can't be symbols.
bool isReservedName(const std::string &name) {
    std::string l = toLower(name);
    return intReg(l) >= 0 || floatReg(l) >= 0 || l == "fp" || l == "sp" || l == "sb" || l == "pc" || l == "tos" ||
           l == "ext";
}

// --- Expressions ----------------------------------------------------------------------------

struct Node;
using NodeP = std::shared_ptr<Node>;
struct Node {
    enum Kind { Num, Sym, Dot, Unary, Binary } kind = Num;
    int64_t num = 0;
    std::string sym;
    char op = 0;
    NodeP a, b;
};

// C-precedence `| ^ & << >> + - * / %`, unary `- + ~`, parentheses, numbers (decimal, octal
// with a leading 0, hex with 0x), 'c' character constants, symbols and `.` (this instruction's
// address).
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
    bool peekIs(char c) {
        skipWs();
        return pos_ < s_.size() && s_[pos_] == c;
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
        while (peekIs('|')) {
            pos_++;
            n = bin('|', n, parseXor());
        }
        return n;
    }
    NodeP parseXor() {
        NodeP n = parseAnd();
        while (eat("^")) n = bin('^', n, parseAnd());
        return n;
    }
    NodeP parseAnd() {
        NodeP n = parseShift();
        while (peekIs('&')) {
            pos_++;
            n = bin('&', n, parseShift());
        }
        return n;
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
    NodeP parseNumber() {
        size_t start = pos_;
        int base = 10;
        if (s_[pos_] == '0' && pos_ + 1 < s_.size() && (s_[pos_ + 1] == 'x' || s_[pos_ + 1] == 'X')) {
            base = 16;
            pos_ += 2;
        } else if (s_[pos_] == '0' && pos_ + 1 < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_ + 1]))) {
            base = 8;
            pos_ += 1;
        }
        size_t b = pos_;
        while (pos_ < s_.size() && isIdentChar(s_[pos_]) && s_[pos_] != '.') pos_++;
        std::string digits = s_.substr(b, pos_ - b);
        std::string whole = s_.substr(start, pos_ - start);
        if (digits.empty()) fail("bad number '" + whole + "'");
        uint64_t v = 0;
        for (char c : digits) {
            int d = std::isdigit(static_cast<unsigned char>(c))   ? c - '0'
                    : std::isxdigit(static_cast<unsigned char>(c)) ? std::tolower(c) - 'a' + 10
                                                                   : 99;
            if (d >= base) {
                fail(base == 8 ? "'" + whole + "' isn't a valid octal number" : "bad number '" + whole + "'");
            }
            if (v > (UINT64_MAX - static_cast<uint64_t>(d)) / static_cast<uint64_t>(base)) {
                fail("number '" + whole + "' is too large");
            }
            v = v * static_cast<uint64_t>(base) + static_cast<uint64_t>(d);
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
        if (std::isdigit(static_cast<unsigned char>(c))) return parseNumber();
        if (isIdentStart(c)) {
            while (pos_ < s_.size() && isIdentChar(s_[pos_])) pos_++;
            auto n = std::make_shared<Node>();
            std::string name = s_.substr(start, pos_ - start);
            if (name == ".") {
                n->kind = Node::Dot;
                return n;
            }
            if (isReservedName(name)) fail("register '" + name + "' can't be used in an expression");
            n->kind = Node::Sym;
            n->sym = name;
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

bool mentionsSymbol(const NodeP &n) {
    if (!n) return false;
    if (n->kind == Node::Sym || n->kind == Node::Dot) return true;
    return mentionsSymbol(n->a) || mentionsSymbol(n->b);
}

// A decimal floating constant: digits with a '.' and/or an exponent (1.5, .25, 2.0e3, 1e-2).
bool isFloatText(const std::string &t) {
    size_t i = 0;
    if (i < t.size() && (t[i] == '+' || t[i] == '-')) i++;
    size_t digits = 0;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) i++, digits++;
    bool sawPoint = false, sawExp = false;
    if (i < t.size() && t[i] == '.') {
        sawPoint = true;
        i++;
        while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) i++, digits++;
    }
    if (digits == 0) return false;
    if (i < t.size() && (t[i] == 'e' || t[i] == 'E')) {
        sawExp = true;
        i++;
        if (i < t.size() && (t[i] == '+' || t[i] == '-')) i++;
        size_t expDigits = 0;
        while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) i++, expDigits++;
        if (expDigits == 0) return false;
    }
    if (i != t.size()) return false;
    return sawPoint || sawExp;
}

// An evaluated expression. `local` counts this object's own labels (+1 added, -1 subtracted)
// and `localSym` names the label when exactly one is added; `ext`/`extSign` name an undefined
// symbol (object mode only). `v` includes every local label's value; `known` is false while a
// forward reference is still unresolved on the first layout pass.
struct Value {
    int64_t v = 0;
    int local = 0;
    std::string localSym;
    std::string ext;
    int extSign = 0;
    bool known = true;
    bool absolute() const { return local == 0 && extSign == 0; }
};

// --- Operands -------------------------------------------------------------------------------

// A general operand: its addressing mode plus the expressions its extension bytes hold.
struct Gen {
    enum Kind { Reg, FReg, RegRel, MemRel, MemSpace, Imm, Abs, Ext, Tos, PcRel, PcDisp };
    Kind kind = Reg;
    int reg = 0;         // Reg/FReg/RegRel register number
    char base = 0;       // MemRel/MemSpace base: 'f' fp, 's' sp, 'b' sb
    NodeP disp1, disp2;  // RegRel/MemSpace/Abs/PcDisp: disp1; MemRel/Ext: disp1 then disp2; PcRel: target
    NodeP imm;
    std::string floatText;
    int index = -1;  // scaled index register
    int scale = 0;   // 0 b, 1 w, 2 d, 3 q
    std::string text;
};

// `t` with a single trailing parenthesized group: the text before the '(' matching the final ')'
// and the text inside, or false when `t` doesn't end that way.
bool splitTrailingParens(const std::string &t, std::string *before, std::string *inside) {
    if (t.empty() || t.back() != ')') return false;
    int depth = 0;
    for (size_t i = t.size(); i-- > 0;) {
        if (t[i] == ')') depth++;
        if (t[i] == '(') {
            depth--;
            if (depth == 0) {
                *before = trim(t.substr(0, i));
                *inside = trim(t.substr(i + 1, t.size() - i - 2));
                return true;
            }
        }
    }
    fail("unbalanced ')' in '" + t + "'");
}

char memBase(const std::string &name) {
    std::string l = toLower(name);
    if (l == "fp") return 'f';
    if (l == "sp") return 's';
    if (l == "sb") return 'b';
    return 0;
}

NodeP zeroOr(const std::string &text) {
    if (trim(text).empty()) return std::make_shared<Node>();
    return parseExpr(text);
}

Gen parseGen(const std::string &raw) {
    Gen g;
    g.text = trim(raw);
    std::string t = g.text;
    if (t.empty()) fail("missing operand");
    if (t.back() == ']') {
        size_t open = t.rfind('[');
        if (open == std::string::npos) fail("unbalanced ']'");
        std::string idx = toLower(trim(t.substr(open + 1, t.size() - open - 2)));
        size_t colon = idx.find(':');
        if (colon == std::string::npos) fail("a scaled index is written '[rN:b]', '[rN:w]', '[rN:d]' or '[rN:q]'");
        g.index = intReg(idx.substr(0, colon));
        if (g.index < 0) fail("scaled index '" + idx.substr(0, colon) + "' must be r0-r7");
        std::string sc = trim(idx.substr(colon + 1));
        if (sc == "b") g.scale = 0;
        else if (sc == "w") g.scale = 1;
        else if (sc == "d") g.scale = 2;
        else if (sc == "q") g.scale = 3;
        else fail("scale '" + sc + "' must be b, w, d or q");
        t = trim(t.substr(0, open));
        if (t.empty()) fail("a scaled index needs a base operand before '['");
        if (t.back() == ']') fail("a scaled index can't be scaled again");
    }
    std::string lower = toLower(t);
    if (lower == "tos") {
        g.kind = Gen::Tos;
        return g;
    }
    if (intReg(t) >= 0) {
        g.kind = Gen::Reg;
        g.reg = intReg(t);
        return g;
    }
    if (floatReg(t) >= 0) {
        g.kind = Gen::FReg;
        g.reg = floatReg(t);
        return g;
    }
    if (t[0] == '$') {
        g.kind = Gen::Imm;
        std::string v = trim(t.substr(1));
        if (isFloatText(v)) {
            g.floatText = v;
        } else {
            g.imm = parseExpr(v);
        }
        return g;
    }
    if (t[0] == '@') {
        g.kind = Gen::Abs;
        g.disp1 = parseExpr(t.substr(1));
        return g;
    }
    if (t[0] == '*') {
        g.kind = Gen::PcDisp;
        g.disp1 = zeroOr(t.substr(1));
        return g;
    }
    if (lower.compare(0, 3, "ext") == 0 && trim(lower.substr(3)).compare(0, 1, "(") == 0) {
        std::string rest = trim(t.substr(3));
        int depth = 0;
        size_t close = std::string::npos;
        for (size_t i = 0; i < rest.size(); i++) {
            if (rest[i] == '(') depth++;
            if (rest[i] == ')' && --depth == 0) {
                close = i;
                break;
            }
        }
        if (close == std::string::npos) fail("missing ')' in external operand '" + t + "'");
        g.kind = Gen::Ext;
        g.disp1 = parseExpr(rest.substr(1, close - 1));
        std::string tail = trim(rest.substr(close + 1));
        if (tail.empty()) {
            g.disp2 = std::make_shared<Node>();
        } else {
            if (tail[0] != '+' && tail[0] != '-') fail("an external operand is written 'ext(n)+disp'");
            g.disp2 = parseExpr(tail);
        }
        return g;
    }
    std::string before, inside;
    if (splitTrailingParens(t, &before, &inside)) {
        std::string innerLower = toLower(inside);
        if (intReg(inside) >= 0) {
            g.kind = Gen::RegRel;
            g.reg = intReg(inside);
            g.disp1 = zeroOr(before);
            return g;
        }
        if (memBase(inside)) {
            g.kind = Gen::MemSpace;
            g.base = memBase(inside);
            g.disp1 = zeroOr(before);
            return g;
        }
        if (innerLower == "pc") {
            g.kind = Gen::PcDisp;
            g.disp1 = zeroOr(before);
            return g;
        }
        std::string before2, inside2;
        if (!inside.empty() && inside.back() == ')' && splitTrailingParens(inside, &before2, &inside2) &&
            memBase(inside2)) {
            g.kind = Gen::MemRel;
            g.base = memBase(inside2);
            g.disp1 = zeroOr(before2);
            g.disp2 = zeroOr(before);
            return g;
        }
        if (floatReg(inside) >= 0 || innerLower == "tos" || innerLower == "ext") {
            fail("'" + inside + "' can't be a base register");
        }
    }
    NodeP e = parseExpr(t);
    if (mentionsSymbol(e)) {
        g.kind = Gen::PcRel;
        g.disp1 = e;
    } else {
        g.kind = Gen::Imm;
        g.imm = e;
    }
    return g;
}

std::vector<std::string> splitOperands(const std::string &s) {
    std::vector<std::string> out;
    int depth = 0;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '\'' && i + 2 < s.size() && s[i + 2] == '\'') {
            cur += s.substr(i, 3);
            i += 2;
            continue;
        }
        if (c == '(' || c == '[') depth++;
        if (c == ')' || c == ']') depth--;
        if (c == ',' && depth == 0) {
            out.push_back(trim(cur));
            cur.clear();
            continue;
        }
        cur += c;
    }
    out.push_back(trim(cur));
    for (const auto &o : out) {
        if (o.empty()) fail("empty operand");
    }
    return out;
}

// The items of a bracketed list `[a,b,c]` (an empty list is `[]`).
std::vector<std::string> bracketItems(const std::string &text, const std::string &what) {
    std::string t = trim(text);
    if (t.size() < 2 || t.front() != '[' || t.back() != ']') fail(what + " is written as a bracketed list, like [r0,r1]");
    std::string inner = trim(t.substr(1, t.size() - 2));
    std::vector<std::string> out;
    if (inner.empty()) return out;
    std::string cur;
    for (char c : inner) {
        if (c == ',') {
            out.push_back(toLower(trim(cur)));
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(toLower(trim(cur)));
    for (const auto &o : out) {
        if (o.empty()) fail("empty item in " + what);
    }
    return out;
}

// --- Lines ----------------------------------------------------------------------------------

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, Dh, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    NodeP expr;
    std::vector<NodeP> data;
    std::string mnemonic;
    std::vector<std::string> operands;
    std::string text;
    int srcLine = 0;
};

std::string stripComment(const std::string &raw) {
    for (size_t i = 0; i < raw.size(); i++) {
        if (raw[i] == '\'' && i + 2 < raw.size() && raw[i + 2] == '\'') {
            i += 2;
            continue;
        }
        if (raw[i] == ';') return raw.substr(0, i);
    }
    return raw;
}

Line parseLine(const std::string &raw) {
    Line line;
    std::string s = trim(stripComment(raw));
    while (!s.empty() && isIdentStart(s[0])) {
        size_t i = 0;
        while (i < s.size() && isIdentChar(s[i])) i++;
        std::string rest = trim(s.substr(i));
        if (!rest.empty() && rest[0] == ':') {
            std::string name = s.substr(0, i);
            if (isReservedName(name) || name == ".") fail("'" + name + "' can't be a label");
            line.labels.push_back(name);
            rest = rest.substr(1);
            if (!rest.empty() && rest[0] == ':') rest = rest.substr(1);
            s = trim(rest);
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
        if (word.empty() || !isIdentStart(word[0]) || word == "." || isReservedName(word)) {
            fail("'" + word + "' can't be assigned");
        }
        line.kind = Line::Equate;
        line.equateName = word;
        line.expr = parseExpr(rest.substr(1));
        return line;
    }
    if (word.empty() || !isIdentStart(word[0])) fail("'" + word + "' isn't an instruction");
    for (char c : word) {
        if (!isIdentChar(c)) fail("'" + word + "' isn't an instruction");
    }

    std::string m = toLower(word);
    if (m == "org") {
        line.kind = Line::Org;
        line.expr = parseExpr(rest);
        return line;
    }
    if (m == "__line") {
        line.kind = Line::DebugLine;
        line.debugLine = std::atoi(rest.c_str());
        return line;
    }
    if (m == "db" || m == ".byte" || m == "dh" || m == ".word" || m == "dw" || m == ".long") {
        line.kind = (m == "db" || m == ".byte") ? Line::Db : (m == "dh" || m == ".word") ? Line::Dh : Line::Dw;
        if (rest.empty()) fail("'" + word + "' needs at least one value");
        for (const auto &item : splitOperands(rest)) line.data.push_back(parseExpr(item));
        return line;
    }
    line.kind = Line::Instr;
    line.mnemonic = m;
    if (!rest.empty()) line.operands = splitOperands(rest);
    return line;
}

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

// --- Instruction table ----------------------------------------------------------------------

// One instruction: its basic instruction word (every fixed field filled in, the general operand,
// short and reg fields zero), that word's length in bytes (1, 2 or 3), and its operands in
// assembly order. Operand tokens:
//   1<a><t> / 2<a><t>  general operand placed in the gen1 / gen2 field; access a is r (read),
//                      w (write), m (read-modify-write), a (address: memory only) or v (register
//                      or memory, never immediate); data type t is b w d (integer), q (a double
//                      word pair, MEI/DEI's destination), f l (floating) or D Q (custom slave)
//   q  4-bit signed quick value          P  dedicated CPU register (LPR/SPR)
//   M  MMU register (LMR/SMR)            c  custom slave register number 0-15 (LCR/SCR)
//   R  general register in format 8's reg field
//   d  displacement constant             x  optional displacement constant, 0 when omitted
//   j  branch target, PC relative        n  MOVM/CMPM length in bytes
//   U  SAVE/ENTER register list          u  RESTORE/EXIT register list (bit order reversed)
//   S  string options (b, w, u)          O  SETCFG options          C  CINV options
//   g  INSS/EXTS offset then length, packed into one byte
struct InstrDef {
    uint32_t word = 0;
    int len = 1;
    std::vector<std::string> ops;
    int elemSize = 0;  // MOVM/CMPM element size in bytes
};

int typeSize(char t) {
    switch (t) {
        case 'b': return 1;
        case 'w': return 2;
        case 'd':
        case 'f':
        case 'D': return 4;
        default: return 8;  // q, l, Q
    }
}
bool isFloatType(char t) { return t == 'f' || t == 'l'; }

const char *const kCondNames[16] = {"eq", "ne", "cs", "cc", "hi", "ls", "gt", "le",
                                    "fs", "fc", "lo", "hs", "lt", "ge", "ut", "uf"};

const std::unordered_map<std::string, InstrDef> &instructionTable() {
    static const std::unordered_map<std::string, InstrDef> table = [] {
        std::unordered_map<std::string, InstrDef> t;
        auto add = [&t](const std::string &name, uint32_t word, int len, const std::string &ops, int elemSize = 0) {
            InstrDef d;
            d.word = word;
            d.len = len;
            std::istringstream in(ops);
            std::string tok;
            while (in >> tok) d.ops.push_back(tok);
            d.elemSize = elemSize;
            if (!t.emplace(name, d).second) throw std::logic_error("duplicate NS32000 mnemonic " + name);
        };
        struct Int {
            const char *sfx;
            uint32_t i;
            char t;
            char wide;  // the type twice as wide, for MEI/DEI's destination
        };
        const Int ints[] = {{"b", 0, 'b', 'w'}, {"w", 1, 'w', 'd'}, {"d", 3, 'd', 'q'}};
        auto s = [](char a, char b) { return std::string(1, a) + b; };

        // Format 0: Bcond, displacement relative to the instruction.
        for (uint32_t c = 0; c < 16; c++) add(std::string("b") + kCondNames[c], c << 4 | 0x0A, 1, "j");
        add("br", 0xEA, 1, "j");

        // Format 1.
        add("bsr", 0x02, 1, "j");
        add("ret", 0x12, 1, "x");
        add("cxp", 0x22, 1, "d");
        add("rxp", 0x32, 1, "x");
        add("rett", 0x42, 1, "x");
        add("reti", 0x52, 1, "");
        add("save", 0x62, 1, "U");
        add("restore", 0x72, 1, "u");
        add("enter", 0x82, 1, "U d");
        add("exit", 0x92, 1, "u");
        add("nop", 0xA2, 1, "");
        add("wait", 0xB2, 1, "");
        add("dia", 0xC2, 1, "");
        add("flag", 0xD2, 1, "");
        add("svc", 0xE2, 1, "");
        add("bpt", 0xF2, 1, "");

        for (const Int &n : ints) {
            std::string sx = n.sfx;
            char ty = n.t;
            // Format 2: gen | short | op | 11 | i.
            auto f2 = [&](uint32_t op) { return 0x0Cu | op << 4 | n.i; };
            add("addq" + sx, f2(0), 2, "q 1" + s('m', ty));
            add("cmpq" + sx, f2(1), 2, "q 1" + s('r', ty));
            add("spr" + sx, f2(2), 2, "P 1" + s('w', ty));
            for (uint32_t c = 0; c < 16; c++) add(std::string("s") + kCondNames[c] + sx, f2(3) | c << 7, 2, "1" + s('w', ty));
            add("acb" + sx, f2(4), 2, "q 1" + s('m', ty) + " j");
            add("movq" + sx, f2(5), 2, "q 1" + s('w', ty));
            add("lpr" + sx, f2(6), 2, "P 1" + s('r', ty));

            // Format 3: gen | op | 11111 | i.
            auto f3 = [&](uint32_t op) { return 0x7Cu | op << 7 | n.i; };
            if (n.i != 3) {
                add("bicpsr" + sx, f3(2), 2, "1" + s('r', ty));
                add("bispsr" + sx, f3(6), 2, "1" + s('r', ty));
            }
            add("adjsp" + sx, f3(10), 2, "1" + s('r', ty));
            add("case" + sx, f3(14), 2, "1" + s('r', ty));

            // Format 4: gen1 | gen2 | op | i.
            auto f4 = [&](uint32_t op) { return op << 2 | n.i; };
            add("add" + sx, f4(0), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("cmp" + sx, f4(1), 2, "1" + s('r', ty) + " 2" + s('r', ty));
            add("bic" + sx, f4(2), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("addc" + sx, f4(4), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("mov" + sx, f4(5), 2, "1" + s('r', ty) + " 2" + s('w', ty));
            add("or" + sx, f4(6), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("sub" + sx, f4(8), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("and" + sx, f4(10), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("subc" + sx, f4(12), 2, "1" + s('r', ty) + " 2" + s('m', ty));
            add("tbit" + sx, f4(13), 2, "1" + s('r', ty) + " 2" + s('v', ty));
            add("xor" + sx, f4(14), 2, "1" + s('r', ty) + " 2" + s('m', ty));

            // Format 5: 0 | short1 | short | 0 | op | i | 00001110.
            auto f5 = [&](uint32_t op) { return 0x0Eu | op << 10 | n.i << 8; };
            add("movs" + sx, f5(0), 3, "S");
            add("cmps" + sx, f5(1), 3, "S");
            add("skps" + sx, f5(3), 3, "S");

            // Format 6: gen1 | gen2 | op | i | 01001110.
            auto f6 = [&](uint32_t op) { return 0x4Eu | op << 10 | n.i << 8; };
            add("rot" + sx, f6(0), 3, "1rb 2" + s('m', ty));
            add("ash" + sx, f6(1), 3, "1rb 2" + s('m', ty));
            add("cbit" + sx, f6(2), 3, "1" + s('r', ty) + " 2" + s('v', ty));
            add("cbiti" + sx, f6(3), 3, "1" + s('r', ty) + " 2" + s('v', ty));
            add("lsh" + sx, f6(5), 3, "1rb 2" + s('m', ty));
            add("sbit" + sx, f6(6), 3, "1" + s('r', ty) + " 2" + s('v', ty));
            add("sbiti" + sx, f6(7), 3, "1" + s('r', ty) + " 2" + s('v', ty));
            add("neg" + sx, f6(8), 3, "1" + s('r', ty) + " 2" + s('w', ty));
            add("not" + sx, f6(9), 3, "1" + s('r', ty) + " 2" + s('w', ty));
            add("subp" + sx, f6(11), 3, "1" + s('r', ty) + " 2" + s('m', ty));
            add("abs" + sx, f6(12), 3, "1" + s('r', ty) + " 2" + s('w', ty));
            add("com" + sx, f6(13), 3, "1" + s('r', ty) + " 2" + s('w', ty));
            add("ibit" + sx, f6(14), 3, "1" + s('r', ty) + " 2" + s('v', ty));
            add("addp" + sx, f6(15), 3, "1" + s('r', ty) + " 2" + s('m', ty));

            // Format 7: gen1 | gen2 | op | i | 11001110.
            auto f7 = [&](uint32_t op) { return 0xCEu | op << 10 | n.i << 8; };
            add("movm" + sx, f7(0), 3, "1ad 2ad n", typeSize(ty));
            add("cmpm" + sx, f7(1), 3, "1ad 2ad n", typeSize(ty));
            add("inss" + sx, f7(2), 3, "1" + s('r', ty) + " 2" + s('v', ty) + " g");
            add("exts" + sx, f7(3), 3, "1" + s('v', ty) + " 2" + s('w', ty) + " g");
            add("mul" + sx, f7(8), 3, "1" + s('r', ty) + " 2" + s('m', ty));
            add("mei" + sx, f7(9), 3, "1" + s('r', ty) + " 2" + s('m', n.wide));
            add("dei" + sx, f7(11), 3, "1" + s('r', ty) + " 2" + s('m', n.wide));
            add("quo" + sx, f7(12), 3, "1" + s('r', ty) + " 2" + s('m', ty));
            add("rem" + sx, f7(13), 3, "1" + s('r', ty) + " 2" + s('m', ty));
            add("mod" + sx, f7(14), 3, "1" + s('r', ty) + " 2" + s('m', ty));
            add("div" + sx, f7(15), 3, "1" + s('r', ty) + " 2" + s('m', ty));

            // Format 8: gen1 | gen2 | reg | op(2) | i | op(1..0) | 101110.
            auto f8 = [&](uint32_t op) { return 0x2Eu | (op & 3) << 6 | n.i << 8 | (op >> 2) << 10; };
            add("ext" + sx, f8(0), 3, "R 1" + s('v', ty) + " 2" + s('w', ty) + " d");
            add("ins" + sx, f8(2), 3, "R 1" + s('r', ty) + " 2" + s('v', ty) + " d");
            add("check" + sx, f8(3), 3, "R 1ad 2" + s('r', ty));
            add("index" + sx, f8(4), 3, "R 1" + s('r', ty) + " 2" + s('r', ty));
            add("ffs" + sx, f8(5), 3, "1" + s('r', ty) + " 2mb");
            add("movsu" + sx, f8(6) | 1u << 11, 3, "1ad 2ad");
            add("movus" + sx, f8(6) | 3u << 11, 3, "1ad 2ad");

            // Format 9: gen1 | gen2 | op | f | i | 00111110.
            for (char fl : {'f', 'l'}) {
                uint32_t f = fl == 'f' ? 1 : 0;
                auto f9 = [&](uint32_t op) { return 0x3Eu | op << 11 | f << 10 | n.i << 8; };
                add("mov" + sx + fl, f9(0), 3, "1" + s('r', ty) + " 2" + s('w', fl));
                add(std::string("round") + fl + sx, f9(4), 3, "1" + s('r', fl) + " 2" + s('w', ty));
                add(std::string("trunc") + fl + sx, f9(5), 3, "1" + s('r', fl) + " 2" + s('w', ty));
                add(std::string("floor") + fl + sx, f9(7), 3, "1" + s('r', fl) + " 2" + s('w', ty));
            }

            // Format 15.1: custom conversions, c = 1 for a 32-bit (D) custom operand, 0 for 64-bit (Q).
            for (char cu : {'d', 'q'}) {
                uint32_t c = cu == 'd' ? 1 : 0;
                char ct = cu == 'd' ? 'D' : 'Q';
                auto f151 = [&](uint32_t op) { return 0x36u | op << 11 | c << 10 | n.i << 8; };
                add(std::string("ccv3") + sx + cu, f151(0), 3, "1" + s('r', ty) + " 2" + s('w', ct));
                add(std::string("ccv2") + cu + sx, f151(4), 3, "1" + s('r', ct) + " 2" + s('w', ty));
                add(std::string("ccv1") + cu + sx, f151(5), 3, "1" + s('r', ct) + " 2" + s('w', ty));
                add(std::string("ccv0") + cu + sx, f151(7), 3, "1" + s('r', ct) + " 2" + s('w', ty));
            }
        }
        add("addr", 9u << 2 | 3, 2, "1ad 2wd");
        add("cxpd", 0x7Cu | 0u << 7 | 3, 2, "1ad");
        add("jump", 0x7Cu | 4u << 7 | 3, 2, "1ad");
        add("jsr", 0x7Cu | 12u << 7 | 3, 2, "1ad");
        add("movst", 0x0Eu | 0u << 10 | 1u << 15, 3, "S");
        add("cmpst", 0x0Eu | 1u << 10 | 1u << 15, 3, "S");
        add("skpst", 0x0Eu | 3u << 10 | 1u << 15, 3, "S");
        add("setcfg", 0x0Eu | 2u << 10 | 3u << 8, 3, "O");
        add("movxbw", 0xCEu | 4u << 10, 3, "1rb 2ww");
        add("movzbw", 0xCEu | 5u << 10, 3, "1rb 2ww");
        add("movzbd", 0xCEu | 6u << 10, 3, "1rb 2wd");
        add("movzwd", 0xCEu | 6u << 10 | 1u << 8, 3, "1rw 2wd");
        add("movxbd", 0xCEu | 7u << 10, 3, "1rb 2wd");
        add("movxwd", 0xCEu | 7u << 10 | 1u << 8, 3, "1rw 2wd");
        add("cvtp", 0x2Eu | 1u << 6 | 3u << 8, 3, "R 1ad 2wd");

        add("lfsr", 0x3Eu | 1u << 11 | 1u << 10 | 3u << 8, 3, "1rd");
        add("movlf", 0x3Eu | 2u << 11 | 1u << 10 | 2u << 8, 3, "1rl 2wf");
        add("movfl", 0x3Eu | 3u << 11 | 0u << 10 | 3u << 8, 3, "1rf 2wl");
        add("sfsr", 0x3Eu | 6u << 11 | 1u << 10 | 3u << 8, 3, "2wd");

        // Format 11 and format 12: gen1 | gen2 | op | 0 | f | 1x111110.
        for (char fl : {'f', 'l'}) {
            uint32_t f = fl == 'f' ? 1 : 0;
            auto f11 = [&](uint32_t op) { return 0xBEu | op << 10 | f << 8; };
            auto f12 = [&](uint32_t op) { return 0xFEu | op << 10 | f << 8; };
            std::string F(1, fl);
            add("add" + F, f11(0), 3, "1r" + F + " 2m" + F);
            add("mov" + F, f11(1), 3, "1r" + F + " 2w" + F);
            add("cmp" + F, f11(2), 3, "1r" + F + " 2r" + F);
            add("sub" + F, f11(4), 3, "1r" + F + " 2m" + F);
            add("neg" + F, f11(5), 3, "1r" + F + " 2w" + F);
            add("div" + F, f11(8), 3, "1r" + F + " 2m" + F);
            add("mul" + F, f11(12), 3, "1r" + F + " 2m" + F);
            add("abs" + F, f11(13), 3, "1r" + F + " 2w" + F);
            add("rem" + F, f12(0), 3, "1r" + F + " 2m" + F);
            add("sqrt" + F, f12(1), 3, "1r" + F + " 2w" + F);
            add("poly" + F, f12(2), 3, "1r" + F + " 2r" + F);
            add("dot" + F, f12(3), 3, "1r" + F + " 2r" + F);
            add("scalb" + F, f12(4), 3, "1r" + F + " 2m" + F);
            add("logb" + F, f12(5), 3, "1r" + F + " 2w" + F);
            add("atan2" + F, f12(12), 3, "1r" + F + " 2m" + F);
            add("sicos" + F, f12(13), 3, "1r" + F + " 2w" + F);
        }

        // Format 14: gen1 | short | 0 | op | i | 00011110.
        add("rdval", 0x1Eu | 0u << 10 | 3u << 8, 3, "1ad");
        add("wrval", 0x1Eu | 1u << 10 | 3u << 8, 3, "1ad");
        add("lmr", 0x1Eu | 2u << 10 | 3u << 8, 3, "M 1rd");
        add("smr", 0x1Eu | 3u << 10 | 3u << 8, 3, "M 1wd");
        add("cinv", 0x1Eu | 9u << 10 | 3u << 8, 3, "C 1rd");

        // Format 15.0 (custom slave, the format 14 layout under ID byte 0x16).
        add("catst0", 0x16u | 0u << 10 | 3u << 8, 3, "1ad");
        add("catst1", 0x16u | 1u << 10 | 3u << 8, 3, "1ad");
        add("lcr", 0x16u | 10u << 10 | 3u << 8, 3, "c 1rd");
        add("scr", 0x16u | 11u << 10 | 3u << 8, 3, "c 1wd");
        // Format 15.1 (the format 9 layout under ID byte 0x36).
        add("lcsr", 0x36u | 1u << 11 | 1u << 10 | 3u << 8, 3, "1rd");
        add("ccv5qd", 0x36u | 2u << 11 | 1u << 10 | 2u << 8, 3, "1rQ 2wD");
        add("ccv4dq", 0x36u | 3u << 11 | 0u << 10 | 3u << 8, 3, "1rD 2wQ");
        add("scsr", 0x36u | 6u << 11 | 1u << 10 | 3u << 8, 3, "2wd");
        // Formats 15.5 and 15.7 (the format 11 layout under ID bytes 0xB6 and 0xF6).
        struct Custom {
            const char *name;
            uint32_t id;
            uint32_t op;
            char access2;
        };
        const Custom customs[] = {
            {"ccal0", 0xB6, 0, 'm'},  {"cmov0", 0xB6, 1, 'w'},  {"ccmp0", 0xB6, 2, 'r'}, {"ccmp1", 0xB6, 3, 'r'},
            {"ccal1", 0xB6, 4, 'm'},  {"cmov2", 0xB6, 5, 'w'},  {"ccal3", 0xB6, 8, 'm'}, {"cmov3", 0xB6, 9, 'w'},
            {"ccal2", 0xB6, 12, 'm'}, {"cmov1", 0xB6, 13, 'w'}, {"ccal4", 0xF6, 0, 'm'}, {"cmov4", 0xF6, 1, 'w'},
            {"ccal8", 0xF6, 2, 'm'},  {"ccal9", 0xF6, 3, 'm'},  {"ccal5", 0xF6, 4, 'm'}, {"cmov6", 0xF6, 5, 'w'},
            {"ccal7", 0xF6, 8, 'm'},  {"cmov7", 0xF6, 9, 'w'},  {"ccal6", 0xF6, 12, 'm'}, {"cmov5", 0xF6, 13, 'w'},
        };
        for (const Custom &c : customs) {
            for (char cu : {'d', 'q'}) {
                uint32_t cbit = cu == 'd' ? 1 : 0;
                char ct = cu == 'd' ? 'D' : 'Q';
                add(std::string(c.name) + cu, c.id | c.op << 10 | cbit << 8, 3, "1" + s('r', ct) + " 2" + s(c.access2, ct));
            }
        }
        return t;
    }();
    return table;
}

// LPR/SPR's dedicated register codes. UPSR (also written US) through CAR, USP and CFG exist on the
// NS32532 only.
int procRegCode(const std::string &name) {
    static const std::unordered_map<std::string, int> codes = {
        {"upsr", 0}, {"us", 0},  {"dcr", 1},  {"bpc", 2},  {"dsr", 3},      {"car", 4},  {"fp", 8},
        {"sp", 9},   {"sb", 10}, {"usp", 11}, {"cfg", 12}, {"psr", 13},     {"intbase", 14}, {"mod", 15},
    };
    auto it = codes.find(toLower(trim(name)));
    return it == codes.end() ? -1 : it->second;
}

// LMR/SMR's MMU register codes: the NS32082's, then the NS32532's on-chip MMU's.
int mmuRegCode(const std::string &name) {
    static const std::unordered_map<std::string, int> codes = {
        {"bpr0", 0},  {"bpr1", 1},  {"pf0", 4},   {"pf1", 5},   {"sc", 8},     {"msr", 10},    {"bcnt", 11},
        {"ptb0", 12}, {"ptb1", 13}, {"eia", 15},  {"mcr", 9},   {"tear", 11},  {"ivar0", 14},  {"ivar1", 15},
    };
    auto it = codes.find(toLower(trim(name)));
    return it == codes.end() ? -1 : it->second;
}

// --- Assembly -------------------------------------------------------------------------------

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

struct Symbol {
    int64_t value = 0;
    bool isLabel = false;
};

constexpr int64_t kDisp4Min = -((int64_t{1} << 29) - (int64_t{1} << 24));
constexpr int64_t kDisp4Max = (int64_t{1} << 29) - 1;

int dispSizeFor(int64_t v) {
    if (v >= -64 && v <= 63) return 1;
    if (v >= -8192 && v <= 8191) return 2;
    return 4;
}

std::vector<uint8_t> encodeDisp(int64_t v, int n) {
    std::vector<uint8_t> out;
    uint32_t u = static_cast<uint32_t>(v);
    if (n == 1) {
        out.push_back(static_cast<uint8_t>(u & 0x7F));
    } else if (n == 2) {
        out.push_back(static_cast<uint8_t>(0x80 | ((u >> 8) & 0x3F)));
        out.push_back(static_cast<uint8_t>(u & 0xFF));
    } else {
        out.push_back(static_cast<uint8_t>(0xC0 | ((u >> 24) & 0x3F)));
        out.push_back(static_cast<uint8_t>((u >> 16) & 0xFF));
        out.push_back(static_cast<uint8_t>((u >> 8) & 0xFF));
        out.push_back(static_cast<uint8_t>(u & 0xFF));
    }
    return out;
}

bool dispFits(int64_t v, int n) {
    if (n == 1) return v >= -64 && v <= 63;
    if (n == 2) return v >= -8192 && v <= 8191;
    return v >= kDisp4Min && v <= kDisp4Max;
}

// One general operand being encoded: its parse and the operand spec it fills.
struct GenSlot {
    Gen g;
    char access = 'r';
    char type = 'd';
    std::string what;
    bool used = false;
};

class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    void run(const std::vector<Line> &lines) {
        first_ = true;
        strict_ = false;
        for (int iteration = 0;; iteration++) {
            if (iteration > 64) throw std::runtime_error("NS32kAssembler: instruction sizes never settled");
            changed_ = false;
            pass(lines);
            bool settled = !changed_ && !first_;
            first_ = false;
            if (settled) break;
        }
        strict_ = true;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    std::unordered_map<std::string, uint32_t> labels() const {
        std::unordered_map<std::string, uint32_t> out;
        for (const auto &[name, sym] : symbols_) {
            if (sym.isLabel) out[name] = static_cast<uint32_t>(sym.value);
        }
        return out;
    }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        defined_.clear();
        offset_ = 0;
        orgBase_ = 0;
        sizeIdx_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                throw std::runtime_error("NS32kAssembler: " + withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    uint32_t here() const { return orgBase_ + offset_; }

    void define(const std::string &name, int64_t value, bool isLabel) {
        if (defined_.count(name)) fail("'" + name + "' is defined more than once");
        defined_[name] = true;
        auto it = symbols_.find(name);
        if (it != symbols_.end() && it->second.value != value) changed_ = true;
        symbols_[name] = {value, isLabel};
    }

    // The byte size of a variable-length field: at least `needed`, and never smaller than any
    // earlier pass chose for it, so sizes only grow and the layout settles.
    int sizeSlot(int needed) {
        if (sizeIdx_ < sizes_.size()) {
            if (needed > sizes_[sizeIdx_]) {
                if (strict_) fail("internal: an instruction changed size on the final pass");
                sizes_[sizeIdx_] = needed;
                changed_ = true;
            }
            return sizes_[sizeIdx_++];
        }
        sizes_.push_back(needed);
        sizeIdx_++;
        changed_ = true;
        return needed;
    }

    void processLine(const Line &line) {
        instrStart_ = here();
        for (const auto &lbl : line.labels) define(lbl, here(), true);
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                Value v = eval(line.expr);
                if (strict_ && allowExternal_ && !v.absolute() && !(v.local == 1 && v.extSign == 0)) {
                    fail("'" + line.equateName + "' must be a number or an address in this object");
                }
                define(line.equateName, v.v, v.local == 1);
                return;
            }
            case Line::Org: {
                Value v = eval(line.expr);
                if (!v.known && strict_) fail("'org' needs a value known when it's reached");
                if (v.v < 0 || v.v > 0xFFFFFFFFll) fail("'org' address " + std::to_string(v.v) + " is outside 32 bits");
                if (offset_ != 0) fail("'org' must come before the first byte");
                orgBase_ = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Dw:
                for (const auto &e : line.data) emitData32(eval(e));
                return;
            case Line::Dh:
                for (const auto &e : line.data) emitPlainLE(eval(e), 2, "data word");
                return;
            case Line::Db:
                for (const auto &e : line.data) emitPlainLE(eval(e), 1, "data byte");
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (strict_) debugLines_.push_back({here(), line.debugLine});
                return;
        }
    }

    Value eval(const NodeP &n) {
        Value r;
        switch (n->kind) {
            case Node::Num:
                r.v = n->num;
                return r;
            case Node::Dot:
                r.v = instrStart_;
                r.local = 1;
                return r;
            case Node::Sym: {
                auto it = symbols_.find(n->sym);
                if (it != symbols_.end()) {
                    r.v = it->second.value;
                    if (it->second.isLabel) {
                        r.local = 1;
                        r.localSym = n->sym;
                    }
                    return r;
                }
                // On the first pass an unknown name may still be a forward reference.
                if (first_ || (!allowExternal_ && !strict_)) {
                    r.known = false;
                    return r;
                }
                if (!allowExternal_) fail("undefined symbol '" + n->sym + "'");
                r.ext = n->sym;
                r.extSign = 1;
                return r;
            }
            case Node::Unary: {
                Value a = eval(n->a);
                if (n->op == '+') return a;
                if (n->op == '-') {
                    a.v = -a.v;
                    a.local = -a.local;
                    a.localSym.clear();
                    a.extSign = -a.extSign;
                    return a;
                }
                requireAbsolute(a, "'~'");
                a.v = ~a.v;
                return a;
            }
            case Node::Binary: {
                Value a = eval(n->a);
                Value b = eval(n->b);
                Value out;
                out.known = a.known && b.known;
                if (n->op == '+' || n->op == '-') {
                    int sign = n->op == '+' ? 1 : -1;
                    out.v = static_cast<int64_t>(static_cast<uint64_t>(a.v) + static_cast<uint64_t>(sign * b.v));
                    out.local = a.local + sign * b.local;
                    if (a.local == 1 && b.local == 0) out.localSym = a.localSym;
                    if (a.local == 0 && b.local == 1 && sign == 1) out.localSym = b.localSym;
                    if (a.extSign && b.extSign) fail("an expression can name only one undefined symbol");
                    out.ext = a.extSign ? a.ext : b.ext;
                    out.extSign = a.extSign ? a.extSign : sign * b.extSign;
                    return out;
                }
                requireAbsolute(a, std::string("'") + n->op + "'");
                requireAbsolute(b, std::string("'") + n->op + "'");
                switch (n->op) {
                    case '*': out.v = static_cast<int64_t>(static_cast<uint64_t>(a.v) * static_cast<uint64_t>(b.v)); break;
                    case '/':
                    case '%':
                        if (b.v == 0) {
                            if (out.known && strict_) fail("division by zero in an expression");
                            out.v = 0;
                        } else {
                            out.v = n->op == '/' ? a.v / b.v : a.v % b.v;
                        }
                        break;
                    case '&': out.v = a.v & b.v; break;
                    case '|': out.v = a.v | b.v; break;
                    case '^': out.v = a.v ^ b.v; break;
                    case '<': out.v = static_cast<int64_t>(static_cast<uint64_t>(a.v) << (b.v & 63)); break;
                    case '>': out.v = a.v >> (b.v & 63); break;
                    default: fail("internal: unknown operator");
                }
                return out;
            }
        }
        fail("internal: unknown expression node");
    }

    void requireAbsolute(const Value &v, const std::string &what) {
        if (strict_ && allowExternal_ && !v.absolute()) fail(what + " needs plain numbers, not addresses");
    }

    // In a whole-program image every label is a plain number; in an object file only a value
    // with no label or undefined symbol in it is.
    bool isNumber(const Value &v) const { return !allowExternal_ || v.absolute(); }
    bool isRelocatable(const Value &v) const {
        return (v.local == 1 && v.extSign == 0) || (v.local == 0 && v.extSign == 1);
    }

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }
    void emitBytes(const std::vector<uint8_t> &b) {
        for (uint8_t x : b) emit8(x);
    }
    void emitLE(uint64_t v, int n) {
        for (int i = 0; i < n; i++) emit8(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
    }
    void emitBE(uint64_t v, int n) {
        for (int i = n - 1; i >= 0; i--) emit8(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
    }

    static void checkRange(int64_t v, int n, const std::string &what) {
        int64_t lo = n == 1 ? -128 : n == 2 ? -32768 : INT32_MIN;
        int64_t hi = n == 1 ? 255 : n == 2 ? 65535 : 0xFFFFFFFFll;
        if (v < lo || v > hi) {
            fail(what + " " + std::to_string(v) + " doesn't fit in " + (n == 1 ? "a byte" : n == 2 ? "a word" : "a double word"));
        }
    }

    void emitPlainLE(const Value &v, int n, const std::string &what) {
        if (strict_) {
            if (!isNumber(v)) fail("a " + what + " can't hold a relocatable address");
            checkRange(v.v, n, what);
        }
        emitLE(static_cast<uint64_t>(v.v), n);
    }

    void addReloc(const Value &v, uint16_t kind) {
        if (!strict_ || !allowExternal_) return;
        if (v.local == 1) relocations_.push_back({offset_, "..", kind});
        if (v.extSign == 1) relocations_.push_back({offset_, v.ext, kind});
    }

    void emitData32(const Value &v) {
        if (strict_) {
            if (allowExternal_ && !v.absolute() && !isRelocatable(v)) fail("this data double word can't be relocated");
            if (isNumber(v)) checkRange(v.v, 4, "data double word");
        }
        addReloc(v, kNs32kRelocAbs32);
        emitLE(static_cast<uint64_t>(v.v), 4);
    }

    // A displacement holding a plain number or an absolute address.
    void emitAbsDisp(const Value &v, const std::string &what) {
        bool reloc = allowExternal_ && !v.absolute();
        int n = sizeSlot(reloc ? 4 : v.known ? dispSizeFor(v.v) : 1);
        if (strict_) {
            if (reloc && !isRelocatable(v)) fail(what + ": this address can't be relocated");
            if (!dispFits(v.v, n)) fail(what + ": " + std::to_string(v.v) + " is outside a displacement's range");
        }
        if (reloc) addReloc(v, kNs32kRelocDisp32);
        emitBytes(encodeDisp(v.v, n));
    }

    // A displacement that must be a plain number (a length, frame size or register offset).
    void emitConstDisp(const Value &v, const std::string &what) {
        if (strict_ && !isNumber(v)) fail(what + " must be a number, not an address");
        int n = sizeSlot(v.known ? dispSizeFor(v.v) : 1);
        if (strict_ && !dispFits(v.v, n)) fail(what + " " + std::to_string(v.v) + " is outside a displacement's range");
        emitBytes(encodeDisp(v.v, n));
    }

    // A program-relative displacement to the address `v`, measured from this instruction's first
    // byte. In an object file a target in another object gets a 4-byte relocated field.
    void emitPcDisp(const Value &v, const std::string &what) {
        bool external = allowExternal_ && v.extSign == 1 && v.local == 0;
        if (strict_ && allowExternal_) {
            if (v.absolute()) fail(what + ": a PC-relative operand needs an address in this program, not a number (use @ for an absolute address)");
            if (!isRelocatable(v)) fail(what + ": this address can't be relocated");
        }
        int64_t rel = v.v - static_cast<int64_t>(instrStart_);
        int n = sizeSlot(external ? 4 : v.known ? dispSizeFor(rel) : 1);
        if (external) {
            int64_t addend = v.v + static_cast<int64_t>(here() - instrStart_);
            if (strict_) relocations_.push_back({offset_, v.ext, kNs32kRelocPcDisp32});
            emitBytes(encodeDisp(addend, 4));
            return;
        }
        if (strict_ && !dispFits(rel, n)) fail(what + ": target is " + std::to_string(rel) + " bytes away, outside a displacement's range");
        emitBytes(encodeDisp(rel, n));
    }

    void emitImmediate(const GenSlot &s) {
        const Gen &g = s.g;
        int size = typeSize(s.type);
        if (isFloatType(s.type)) {
            double d = 0;
            if (!g.floatText.empty()) {
                d = std::strtod(g.floatText.c_str(), nullptr);
            } else {
                Value v = eval(g.imm);
                if (strict_ && !isNumber(v)) fail(s.what + ": a floating immediate needs a numeric constant");
                d = static_cast<double>(v.v);
            }
            if (size == 4) {
                float f = static_cast<float>(d);
                if (strict_ && std::isinf(f) && !std::isinf(d)) fail(s.what + ": " + g.text + " is outside single precision's range");
                uint32_t bits;
                std::memcpy(&bits, &f, sizeof bits);
                emitBE(bits, 4);
            } else {
                uint64_t bits;
                std::memcpy(&bits, &d, sizeof bits);
                emitBE(bits, 8);
            }
            return;
        }
        if (!g.floatText.empty()) fail(s.what + ": a floating constant needs a floating-point operand");
        Value v = eval(g.imm);
        if (size == 4) {
            if (strict_) {
                if (allowExternal_ && !v.absolute() && !isRelocatable(v)) fail(s.what + ": this immediate can't be relocated");
                if (isNumber(v)) checkRange(v.v, 4, s.what + " immediate");
            }
            addReloc(v, kNs32kRelocImm32);
            emitBE(static_cast<uint64_t>(v.v), 4);
            return;
        }
        if (strict_) {
            if (!isNumber(v)) fail(s.what + ": only a double-word immediate can hold an address");
            if (size <= 2) checkRange(v.v, size, s.what + " immediate");
        }
        emitBE(static_cast<uint64_t>(v.v), size);
    }

    static std::string where(const std::string &text, const std::string &m, size_t i) {
        return "operand " + std::to_string(i + 1) + " of '" + m + "' ('" + text + "')";
    }

    // The 5-bit mode field for `g`, before any scaled index wraps it.
    static uint32_t baseMode(const Gen &g) {
        switch (g.kind) {
            case Gen::Reg:
            case Gen::FReg: return static_cast<uint32_t>(g.reg);
            case Gen::RegRel: return 8u + static_cast<uint32_t>(g.reg);
            case Gen::MemRel: return g.base == 'f' ? 0x10u : g.base == 's' ? 0x11u : 0x12u;
            case Gen::Imm: return 0x14;
            case Gen::Abs: return 0x15;
            case Gen::Ext: return 0x16;
            case Gen::Tos: return 0x17;
            case Gen::MemSpace: return g.base == 'f' ? 0x18u : g.base == 's' ? 0x19u : 0x1Au;
            case Gen::PcRel:
            case Gen::PcDisp: return 0x1B;
        }
        return 0;
    }

    void checkGen(const GenSlot &s) {
        const Gen &g = s.g;
        bool isFloat = isFloatType(s.type);
        if (g.kind == Gen::FReg && g.index >= 0) fail(s.what + ": a scaled index's base register is r0-r7");
        if (g.index >= 0) {
            if (g.kind == Gen::Imm) fail(s.what + ": an immediate can't be scaled");
            return;
        }
        if (g.kind == Gen::Reg && isFloat) fail(s.what + ": a floating operand's register is f0-f7, not r" + std::to_string(g.reg));
        if (g.kind == Gen::FReg && !isFloat) fail(s.what + ": f" + std::to_string(g.reg) + " is a floating-point register; this operand needs r0-r7");
        if (g.kind == Gen::Reg || g.kind == Gen::FReg) {
            if (s.access == 'a') fail(s.what + ": a register has no address");
            if ((s.type == 'q' || s.type == 'Q') && g.kind == Gen::Reg && g.reg == 7) {
                fail(s.what + ": a double-word pair needs r0-r6 (it occupies rN and rN+1)");
            }
        }
        if (g.kind == Gen::Imm) {
            if (s.access != 'r') fail(s.what + ": an immediate can only be a read operand");
        }
    }

    // `[r0,r2]` as SAVE/ENTER's register mask (bit n = rN), or reversed for RESTORE/EXIT.
    uint8_t regMask(const std::string &text, bool reversed, const std::string &what) {
        uint8_t mask = 0;
        for (const auto &item : bracketItems(text, what)) {
            int r = intReg(item);
            if (r < 0) fail(what + ": '" + item + "' isn't r0-r7");
            uint8_t bit = static_cast<uint8_t>(1u << (reversed ? 7 - r : r));
            if (mask & bit) fail(what + ": r" + std::to_string(r) + " is listed twice");
            mask |= bit;
        }
        return mask;
    }

    int64_t constant(const std::string &text, const std::string &what) {
        Value v = eval(parseExpr(text));
        if (strict_ && !isNumber(v)) fail(what + " must be a number, not an address");
        return v.v;
    }

    void encodeInstr(const std::string &m, const std::vector<std::string> &ops) {
        auto it = instructionTable().find(m);
        if (it == instructionTable().end()) fail("unknown instruction '" + m + "'");
        const InstrDef &def = it->second;

        size_t minOps = 0, maxOps = 0;
        for (const auto &tok : def.ops) {
            if (tok == "S") {
                maxOps += 3;
            } else if (tok == "g") {
                minOps += 2;
                maxOps += 2;
            } else if (tok == "x") {
                maxOps += 1;
            } else {
                minOps += 1;
                maxOps += 1;
            }
        }
        if (ops.size() < minOps || ops.size() > maxOps) {
            if (maxOps == 0) fail("'" + m + "' takes no operand");
            std::string want = minOps == maxOps ? std::to_string(minOps) : std::to_string(minOps) + " to " + std::to_string(maxOps);
            fail("'" + m + "' takes " + want + (maxOps == 1 ? " operand" : " operands") + ", not " + std::to_string(ops.size()));
        }

        uint32_t word = def.word;
        int shortShift = def.len == 2 ? 7 : 15;
        int gen1Shift = def.len == 2 ? 11 : 19;
        int gen2Shift = def.len == 2 ? 6 : 14;
        GenSlot slots[2];
        // Implied operands, emitted after the general operands' extensions, in assembly order.
        struct Implied {
            char kind;
            std::string text;
            std::string what;
            int64_t value;
        };
        std::vector<Implied> implied;

        size_t ai = 0;
        for (const auto &tok : def.ops) {
            if (tok[0] == '1' || tok[0] == '2') {
                GenSlot &s = slots[tok[0] - '1'];
                s.used = true;
                s.access = tok[1];
                s.type = tok.size() > 2 ? tok[2] : 'd';
                s.what = where(ops[ai], m, ai);
                s.g = parseGen(ops[ai]);
                checkGen(s);
                ai++;
                continue;
            }
            std::string what = where(ai < ops.size() ? ops[ai] : "", m, ai);
            switch (tok[0]) {
                case 'q': {
                    int64_t q = constant(ops[ai], what);
                    if (strict_ && (q < -8 || q > 7)) fail(what + ": quick value " + std::to_string(q) + " is outside -8..7");
                    word |= (static_cast<uint32_t>(q) & 0xF) << shortShift;
                    ai++;
                    break;
                }
                case 'P': {
                    int code = procRegCode(ops[ai]);
                    if (code < 0) fail(what + ": '" + ops[ai] + "' isn't a dedicated register (upsr, dcr, bpc, dsr, car, fp, sp, sb, usp, cfg, psr, intbase, mod)");
                    word |= static_cast<uint32_t>(code) << shortShift;
                    ai++;
                    break;
                }
                case 'M': {
                    int code = mmuRegCode(ops[ai]);
                    if (code < 0) fail(what + ": '" + ops[ai] + "' isn't an MMU register");
                    word |= static_cast<uint32_t>(code) << shortShift;
                    ai++;
                    break;
                }
                case 'c': {
                    int64_t c = constant(ops[ai], what);
                    if (strict_ && (c < 0 || c > 15)) fail(what + ": custom register " + std::to_string(c) + " is outside 0..15");
                    word |= (static_cast<uint32_t>(c) & 0xF) << shortShift;
                    ai++;
                    break;
                }
                case 'R': {
                    int r = intReg(ops[ai]);
                    if (r < 0) fail(what + ": must be a general register r0-r7");
                    word |= static_cast<uint32_t>(r) << 11;
                    ai++;
                    break;
                }
                case 'U':
                case 'u':
                    implied.push_back({'B', "", what, regMask(ops[ai], tok[0] == 'u', what)});
                    ai++;
                    break;
                case 'd':
                    implied.push_back({'d', ops[ai], what, 0});
                    ai++;
                    break;
                case 'x':
                    implied.push_back({'d', ai < ops.size() ? ops[ai] : "0", what, 0});
                    if (ai < ops.size()) ai++;
                    break;
                case 'j':
                    implied.push_back({'j', ops[ai], what, 0});
                    ai++;
                    break;
                case 'n':
                    implied.push_back({'n', ops[ai], what, def.elemSize});
                    ai++;
                    break;
                case 'g': {
                    std::string what2 = where(ops[ai + 1], m, ai + 1);
                    int64_t off = constant(ops[ai], what);
                    int64_t len = constant(ops[ai + 1], what2);
                    if (strict_ && (off < 0 || off > 7)) fail(what + ": bit offset " + std::to_string(off) + " is outside 0..7");
                    if (strict_ && (len < 1 || len > 32)) fail(what2 + ": field length " + std::to_string(len) + " is outside 1..32");
                    implied.push_back({'B', "", what, ((off & 7) << 5) | ((len - 1) & 31)});
                    ai += 2;
                    break;
                }
                case 'S': {
                    uint32_t opt = 0;
                    bool sawB = false, sawUW = false;
                    std::vector<std::string> items;
                    for (; ai < ops.size(); ai++) {
                        if (trim(ops[ai])[0] == '[') {
                            for (const auto &item : bracketItems(ops[ai], where(ops[ai], m, ai))) items.push_back(item);
                        } else {
                            items.push_back(toLower(trim(ops[ai])));
                        }
                    }
                    for (const std::string &o : items) {
                        if (o == "b" && !sawB) {
                            opt |= 1;
                            sawB = true;
                        } else if ((o == "w" || o == "u") && !sawUW) {
                            opt |= o == "w" ? 2u : 6u;
                            sawUW = true;
                        } else {
                            fail("'" + m + "': string options are b (backward) and one of w (while match) or u (until match)");
                        }
                    }
                    word |= opt << 16;
                    break;
                }
                case 'O': {
                    static const char *const names[] = {"i", "f", "m", "c", "ff", "fm", "fc", "p"};
                    uint32_t cfg = 0;
                    for (const auto &item : bracketItems(ops[ai], what)) {
                        int bit = -1;
                        for (int b = 0; b < 8; b++) {
                            if (item == names[b]) bit = b;
                        }
                        if (bit < 0) fail(what + ": '" + item + "' isn't a configuration option (i, f, m, c, ff, fm, fc, p)");
                        cfg |= 1u << bit;
                    }
                    word |= cfg << 15;
                    ai++;
                    break;
                }
                case 'C': {
                    uint32_t opt = 0;
                    for (const auto &item : bracketItems(ops[ai], what)) {
                        if (item == "a") opt |= 4;
                        else if (item == "i") opt |= 2;
                        else if (item == "d") opt |= 1;
                        else fail(what + ": '" + item + "' isn't a cache option (a, i, d)");
                    }
                    word |= opt << shortShift;
                    ai++;
                    break;
                }
                default:
                    fail("internal: bad operand token '" + tok + "'");
            }
        }

        // Mode fields: gen1/gen2, with a scaled index's mode in place of its base's.
        for (int i = 0; i < 2; i++) {
            uint32_t mode = 0;
            if (slots[i].used) {
                const Gen &g = slots[i].g;
                mode = g.index >= 0 ? 0x1Cu + static_cast<uint32_t>(g.scale) : baseMode(g);
            }
            word |= mode << (i == 0 ? gen1Shift : gen2Shift);
        }
        emitLE(word, def.len);
        for (const GenSlot &s : slots) {
            if (s.used && s.g.index >= 0) emit8(static_cast<uint8_t>(baseMode(s.g) << 3 | static_cast<uint32_t>(s.g.index)));
        }
        for (const GenSlot &s : slots) {
            if (s.used) emitExtension(s);
        }
        for (const Implied &imp : implied) {
            switch (imp.kind) {
                case 'B':
                    emit8(static_cast<uint8_t>(imp.value));
                    break;
                case 'd':
                    emitConstDisp(eval(parseExpr(imp.text)), imp.what);
                    break;
                case 'j': {
                    Gen g = parseGen(imp.text);
                    bool bareNumber = g.kind == Gen::Imm && g.index < 0 && trim(imp.text)[0] != '$';
                    if (g.kind != Gen::PcRel && !bareNumber) {
                        fail(imp.what + ": a branch target is a label or address");
                    }
                    emitPcDisp(eval(g.kind == Gen::PcRel ? g.disp1 : g.imm), imp.what);
                    break;
                }
                case 'n': {
                    int64_t bytes = constant(imp.text, imp.what);
                    int64_t esize = imp.value;
                    if (strict_ && (bytes < esize || bytes > 16 || bytes % esize != 0)) {
                        fail(imp.what + ": block length " + std::to_string(bytes) + " must be 1 to 16 bytes, a multiple of " +
                             std::to_string(esize));
                    }
                    Value v;
                    v.v = bytes - esize;
                    emitConstDisp(v, imp.what);
                    break;
                }
                default:
                    fail("internal: bad implied operand");
            }
        }
    }

    void emitExtension(const GenSlot &s) {
        const Gen &g = s.g;
        switch (g.kind) {
            case Gen::Reg:
            case Gen::FReg:
            case Gen::Tos:
                return;
            case Gen::RegRel:
            case Gen::MemSpace:
            case Gen::Abs:
                emitAbsDisp(eval(g.disp1), s.what);
                return;
            case Gen::MemRel:
            case Gen::Ext:
                emitAbsDisp(eval(g.disp1), s.what);
                emitAbsDisp(eval(g.disp2), s.what);
                return;
            case Gen::Imm:
                emitImmediate(s);
                return;
            case Gen::PcRel:
                emitPcDisp(eval(g.disp1), s.what);
                return;
            case Gen::PcDisp:
                emitConstDisp(eval(g.disp1), s.what);
                return;
        }
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, Symbol> symbols_;
    std::unordered_map<std::string, bool> defined_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::vector<int> sizes_;
    size_t sizeIdx_ = 0;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t instrStart_ = 0;
    bool first_ = true;
    bool strict_ = false;
    bool changed_ = false;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kNs32kCoffMachine;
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.kind});
    }
    return obj;
}

std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                          const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    auto labels = a.labels();
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = labels.at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_"
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

std::vector<Line> parseOrThrow(const std::string &asmText) {
    try {
        return parseProgram(asmText);
    } catch (const AsmError &e) {
        throw std::runtime_error("NS32kAssembler: " + e.msg);
    }
}

}  // namespace

std::vector<uint8_t> encodeNs32kDisplacement(int64_t v, int n) {
    if ((n != 1 && n != 2 && n != 4) || !dispFits(v, n)) {
        throw std::runtime_error("NS32000 displacement " + std::to_string(v) + " doesn't fit in " + std::to_string(n) + " bytes");
    }
    return encodeDisp(v, n);
}

int32_t decodeNs32kDisplacement(const std::vector<uint8_t> &bytes, size_t at, int *length) {
    uint8_t b0 = bytes.at(at);
    if (!(b0 & 0x80)) {
        *length = 1;
        return (b0 & 0x40) ? static_cast<int32_t>(b0) - 0x80 : b0;
    }
    if (!(b0 & 0x40)) {
        *length = 2;
        int32_t v = (b0 & 0x3F) << 8 | bytes.at(at + 1);
        return (v & 0x2000) ? v - 0x4000 : v;
    }
    *length = 4;
    int64_t v = static_cast<int64_t>(b0 & 0x3F) << 24 | static_cast<int64_t>(bytes.at(at + 1)) << 16 |
                static_cast<int64_t>(bytes.at(at + 2)) << 8 | bytes.at(at + 3);
    return static_cast<int32_t>((v & 0x20000000) ? v - 0x40000000 : v);
}

std::string assembleNs32k(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleNs32kDebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleNs32kObject(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
