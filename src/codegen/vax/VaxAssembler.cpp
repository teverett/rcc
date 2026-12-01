#include "VaxAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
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

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '$'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '$'; }

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
}

// r0-r11, then AP (r12), FP (r13), SP (r14) and PC (r15); -1 otherwise.
int regNumber(const std::string &name) {
    std::string l = toLower(name);
    if (l == "ap") return 12;
    if (l == "fp") return 13;
    if (l == "sp") return 14;
    if (l == "pc") return 15;
    if (l.size() >= 2 && l.size() <= 3 && l[0] == 'r') {
        int n = 0;
        for (size_t i = 1; i < l.size(); i++) {
            if (!std::isdigit(static_cast<unsigned char>(l[i]))) return -1;
            n = n * 10 + (l[i] - '0');
        }
        if (l.size() == 3 && l[1] == '0') return -1;
        return n <= 15 ? n : -1;
    }
    return -1;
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
// with a leading 0, hex with 0x), 'c' character constants, symbols and `.`.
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
        while (pos_ < s_.size() && isIdentChar(s_[pos_])) pos_++;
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
            if (regNumber(name) >= 0) fail("register '" + name + "' can't be used in an expression");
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
    if (sawExp) return true;
    // A bare integer with a leading 0 is octal, never floating.
    return sawPoint;
}

// An evaluated expression. `local` counts this object's own labels (+1 added, -1 subtracted)
// and `localSym` names the label when exactly one is added; `ext`/`extSign` name an undefined
// symbol (object mode only). `v` includes every local label's value; `known` is false while a
// forward reference is still unresolved in pass 1.
struct Value {
    int64_t v = 0;
    int local = 0;
    std::string localSym;
    int64_t localBase = 0;
    std::string ext;
    int extSign = 0;
    bool known = true;
    bool absolute() const { return local == 0 && extSign == 0; }
};

// --- Floating point -------------------------------------------------------------------------

// A decimal constant: `digits` x 10^exp10, with a separate sign.
struct Decimal {
    bool negative = false;
    std::string digits;
    int exp10 = 0;
};

Decimal decimalOf(int64_t v) {
    Decimal d;
    d.negative = v < 0;
    uint64_t mag = d.negative ? 0 - static_cast<uint64_t>(v) : static_cast<uint64_t>(v);
    d.digits = std::to_string(mag);
    return d;
}

// `text` already passed isFloatText().
Decimal parseDecimal(const std::string &text) {
    Decimal d;
    size_t i = 0;
    if (text[i] == '+' || text[i] == '-') d.negative = text[i++] == '-';
    for (; i < text.size() && text[i] != 'e' && text[i] != 'E'; i++) {
        if (text[i] == '.') continue;
        d.digits += text[i];
    }
    size_t point = text.find('.');
    size_t expAt = text.find_first_of("eE");
    if (point != std::string::npos) {
        size_t fracEnd = expAt == std::string::npos ? text.size() : expAt;
        d.exp10 -= static_cast<int>(fracEnd - point - 1);
    }
    if (expAt != std::string::npos) {
        long e = std::strtol(text.c_str() + expAt + 1, nullptr, 10);
        if (e > 100000 || e < -100000) fail("floating constant '" + text + "' is out of range");
        d.exp10 += static_cast<int>(e);
    }
    return d;
}

// A non-negative arbitrary-precision integer, little-endian base 2^32.
using Big = std::vector<uint32_t>;

void bigTrim(Big &a) {
    while (!a.empty() && a.back() == 0) a.pop_back();
}

void bigMulAdd(Big &a, uint32_t mul, uint32_t add) {
    uint64_t carry = add;
    for (uint32_t &w : a) {
        uint64_t t = static_cast<uint64_t>(w) * mul + carry;
        w = static_cast<uint32_t>(t);
        carry = t >> 32;
    }
    if (carry) a.push_back(static_cast<uint32_t>(carry));
}

int bigBits(const Big &a) {
    if (a.empty()) return 0;
    int n = static_cast<int>(a.size() - 1) * 32;
    for (uint32_t top = a.back(); top; top >>= 1) n++;
    return n;
}

bool bigBit(const Big &a, int i) {
    size_t w = static_cast<size_t>(i / 32);
    return w < a.size() && ((a[w] >> (i % 32)) & 1);
}

void bigSetBit(Big &a, int i) {
    size_t w = static_cast<size_t>(i / 32);
    if (a.size() <= w) a.resize(w + 1, 0);
    a[w] |= uint32_t{1} << (i % 32);
}

Big bigShl(const Big &a, int n) {
    Big out(a.size() + static_cast<size_t>(n / 32) + 1, 0);
    for (int i = bigBits(a) - 1; i >= 0; i--) {
        if (bigBit(a, i)) bigSetBit(out, i + n);
    }
    bigTrim(out);
    return out;
}

int bigCmp(const Big &a, const Big &b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    for (size_t i = a.size(); i-- > 0;) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

void bigSub(Big &a, const Big &b) {
    int64_t borrow = 0;
    for (size_t i = 0; i < a.size(); i++) {
        int64_t t = static_cast<int64_t>(a[i]) - borrow - (i < b.size() ? static_cast<int64_t>(b[i]) : 0);
        borrow = t < 0 ? 1 : 0;
        a[i] = static_cast<uint32_t>(t + (borrow ? (int64_t{1} << 32) : 0));
    }
    bigTrim(a);
}

// `d`'s magnitude rounded to `p` significant bits (round to nearest, ties to even):
// mant / 2^p * 2^exp, with mant in [2^(p-1), 2^p). `exact` is false if rounding changed it.
struct Rounded {
    bool zero = false;
    Big mant;
    int exp = 0;
    bool exact = true;
};

Rounded roundDecimal(const Decimal &d, int p) {
    Rounded r;
    Big num{0}, den{1};
    for (char c : d.digits) bigMulAdd(num, 10, static_cast<uint32_t>(c - '0'));
    bigTrim(num);
    if (num.empty()) {
        r.zero = true;
        return r;
    }
    if (d.exp10 > 6000 || d.exp10 < -6000) fail("floating constant is out of range");
    for (int i = 0; i < (d.exp10 > 0 ? d.exp10 : -d.exp10); i++) bigMulAdd(d.exp10 > 0 ? num : den, 10, 0);
    int shift = (p + 3) - (bigBits(num) - bigBits(den));
    Big n = shift >= 0 ? bigShl(num, shift) : num;
    Big dd = shift < 0 ? bigShl(den, -shift) : den;
    Big q, rem;
    for (int i = bigBits(n) - 1; i >= 0; i--) {
        rem = bigShl(rem, 1);
        if (bigBit(n, i)) bigSetBit(rem, 0);
        if (bigCmp(rem, dd) >= 0) {
            bigSub(rem, dd);
            bigSetBit(q, i);
        }
    }
    int drop = bigBits(q) - p;
    bool round = bigBit(q, drop - 1);
    bool sticky = !rem.empty();
    for (int i = 0; i < drop - 1 && !sticky; i++) sticky = bigBit(q, i);
    Big mant;
    for (int i = 0; i < p; i++) {
        if (bigBit(q, i + drop)) bigSetBit(mant, i);
    }
    if (round && (sticky || bigBit(mant, 0))) {
        bigMulAdd(mant, 1, 1);
        if (bigBits(mant) > p) {
            Big halved;
            for (int i = 1; i <= p; i++) {
                if (bigBit(mant, i)) bigSetBit(halved, i - 1);
            }
            mant = halved;
            drop++;
        }
    }
    r.mant = mant;
    r.exp = p + drop - shift;
    r.exact = !round && !sticky;
    return r;
}

struct FloatFormat {
    const char *name;
    int bytes;
    int expBits;
    int bias;
    int precision;  // significant bits, the hidden leading 1 included
};

FloatFormat floatFormat(char type) {
    switch (type) {
        case 'f': return {"F_floating", 4, 8, 128, 24};
        case 'd': return {"D_floating", 8, 8, 128, 56};
        case 'g': return {"G_floating", 8, 11, 1024, 53};
        default: return {"H_floating", 16, 15, 16384, 113};
    }
}

// The VAX encoding of `d`: sign, excess-`bias` exponent and a normalized fraction 0.1fff with
// its leading 1 hidden, packed most significant bit first into 16-bit words that are stored
// low byte first, first word first.
std::vector<uint8_t> encodeFloat(const Decimal &d, char type) {
    FloatFormat f = floatFormat(type);
    std::vector<uint8_t> out(static_cast<size_t>(f.bytes), 0);
    Rounded r = roundDecimal(d, f.precision);
    if (r.zero) return out;
    int64_t exp = static_cast<int64_t>(r.exp) + f.bias;
    if (exp < 1 || exp >= (int64_t{1} << f.expBits)) {
        fail(std::string("floating constant is outside ") + f.name + "'s range");
    }
    int totalBits = f.bytes * 8;
    std::vector<int> bits(static_cast<size_t>(totalBits), 0);
    bits[0] = d.negative ? 1 : 0;
    for (int i = 0; i < f.expBits; i++) bits[static_cast<size_t>(1 + i)] = static_cast<int>((exp >> (f.expBits - 1 - i)) & 1);
    for (int i = 0; i < f.precision - 1; i++) {
        bits[static_cast<size_t>(1 + f.expBits + i)] = bigBit(r.mant, f.precision - 2 - i) ? 1 : 0;
    }
    for (int w = 0; w < f.bytes / 2; w++) {
        unsigned word = 0;
        for (int i = 0; i < 16; i++) word = (word << 1) | static_cast<unsigned>(bits[static_cast<size_t>(w * 16 + i)]);
        out[static_cast<size_t>(w * 2)] = static_cast<uint8_t>(word & 0xFF);
        out[static_cast<size_t>(w * 2 + 1)] = static_cast<uint8_t>(word >> 8);
    }
    return out;
}

// The 6-bit short literal holding `d` for a floating operand ((8+fff)/16 * 2^eee, encoded
// eee<<3 | fff), or -1 if `d` isn't one of those 64 values.
int floatLiteral(const Decimal &d) {
    if (d.negative) return -1;
    Rounded r = roundDecimal(d, 4);
    if (r.zero || !r.exact || r.exp < 0 || r.exp > 7) return -1;
    return r.exp << 3 | static_cast<int>(r.mant.at(0) & 7);
}

// --- Operands -------------------------------------------------------------------------------

// The addressing modes of a general operand specifier, plus the PC forms VAX MACRO spells
// separately: immediate (#), absolute (@#) and PC relative (a bare address, @ for deferred).
struct Operand {
    enum Kind { Reg, RegDef, AutoDec, AutoInc, AutoIncDef, Disp, DispDef, Imm, Abs, Rel, RelDef };
    Kind kind = Reg;
    int reg = 0;
    int index = -1;    // the index register of `base[Rx]`
    char force = 0;    // 'S'/'I' for an immediate, 'B'/'W'/'L' for a displacement
    NodeP expr;
    std::string floatText;  // an immediate's floating constant (#1.5)
    std::string text;
};

// `(name)` with `name` a general register: that register's number, else -1.
int parenReg(const std::string &s) {
    if (s.size() < 3 || s.front() != '(' || s.back() != ')') return -1;
    return regNumber(trim(s.substr(1, s.size() - 2)));
}

// A leading `X^` mode prefix (S^, I^, B^, W^, L^), upper-cased, or 0.
char modePrefix(const std::string &t) {
    if (t.size() >= 2 && t[1] == '^') {
        char c = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
        if (c == 'S' || c == 'I' || c == 'B' || c == 'W' || c == 'L') return c;
        fail("'" + t.substr(0, 2) + "' isn't a VAX mode prefix (S^, I^, B^, W^ or L^)");
    }
    return 0;
}

Operand parseOperand(const std::string &raw) {
    Operand op;
    op.text = trim(raw);
    std::string t = op.text;
    if (t.empty()) fail("missing operand");
    if (t.back() == ']') {
        size_t open = t.rfind('[');
        if (open == std::string::npos) fail("unbalanced ']'");
        std::string idx = trim(t.substr(open + 1, t.size() - open - 2));
        op.index = regNumber(idx);
        if (op.index < 0) fail("index '" + idx + "' must be a register");
        t = trim(t.substr(0, open));
        if (t.empty()) fail("index mode needs a base operand before '['");
        if (t.back() == ']') fail("index mode can't be indexed again");
    }
    bool deferred = false;
    if (t[0] == '@') {
        deferred = true;
        t = trim(t.substr(1));
        if (t.empty()) fail("'@' needs an operand");
    }
    char prefix = modePrefix(t);
    if (prefix) t = trim(t.substr(2));
    if (t.empty()) fail("missing operand after the mode prefix");

    if (t[0] == '#') {
        if (prefix == 'B' || prefix == 'W' || prefix == 'L') fail("'" + std::string(1, prefix) + "^' doesn't apply to an immediate");
        if (deferred) {
            if (prefix) fail("absolute mode (@#) takes no S^/I^ prefix");
            op.kind = Operand::Abs;
        } else {
            op.kind = Operand::Imm;
            op.force = prefix;
        }
        std::string val = trim(t.substr(1));
        if (op.kind == Operand::Imm && isFloatText(val)) {
            op.floatText = val;
        } else {
            op.expr = parseExpr(val);
        }
        return op;
    }
    if (prefix == 'S' || prefix == 'I') fail("'" + std::string(1, prefix) + "^' needs an immediate ('" + std::string(1, prefix) + "^#value')");
    op.force = prefix;

    if (int r = regNumber(t); r >= 0) {
        if (prefix) fail("a register takes no mode prefix");
        op.kind = deferred ? Operand::RegDef : Operand::Reg;
        op.reg = r;
        return op;
    }
    if (t.back() == '+' && parenReg(trim(t.substr(0, t.size() - 1))) >= 0) {
        if (prefix) fail("autoincrement takes no mode prefix");
        op.kind = deferred ? Operand::AutoIncDef : Operand::AutoInc;
        op.reg = parenReg(trim(t.substr(0, t.size() - 1)));
        return op;
    }
    if (t[0] == '-' && parenReg(trim(t.substr(1))) >= 0) {
        if (prefix) fail("autodecrement takes no mode prefix");
        if (deferred) fail("the VAX has no autodecrement deferred mode");
        op.kind = Operand::AutoDec;
        op.reg = parenReg(trim(t.substr(1)));
        return op;
    }
    if (parenReg(t) >= 0) {
        op.reg = parenReg(t);
        if (deferred) {
            op.kind = Operand::DispDef;
            op.expr = std::make_shared<Node>();
        } else {
            if (prefix) fail("register deferred takes no mode prefix");
            op.kind = Operand::RegDef;
        }
        return op;
    }
    if (t.back() == ')') {
        size_t open = t.rfind('(');
        if (open != std::string::npos && open > 0 && parenReg(t.substr(open)) >= 0) {
            op.kind = deferred ? Operand::DispDef : Operand::Disp;
            op.reg = parenReg(t.substr(open));
            op.expr = parseExpr(t.substr(0, open));
            return op;
        }
    }
    op.kind = deferred ? Operand::RelDef : Operand::Rel;
    op.expr = parseExpr(t);
    return op;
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

// --- Lines ----------------------------------------------------------------------------------

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, Dh, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    NodeP expr;
    std::vector<NodeP> data;
    std::string mnemonic;
    std::vector<Operand> operands;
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
            if (regNumber(name) >= 0 || name == ".") fail("'" + name + "' can't be a label");
            line.labels.push_back(name);
            rest = rest.substr(1);
            if (!rest.empty() && rest[0] == ':') rest = rest.substr(1);  // `name::`, a global label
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
        if (word.empty() || !isIdentStart(word[0]) || word == "." || regNumber(word) >= 0) {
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
    if (!rest.empty()) {
        for (const auto &o : splitOperands(rest)) line.operands.push_back(parseOperand(o));
    }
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

// One operand of an instruction: access type (r read, m modify, w write, a address, v bit-field
// base, b branch displacement) and data type (b w l q o integer, f d g h floating; for a branch,
// the displacement's size, b or w).
struct OpSpec {
    char access;
    char type;
};

struct InstrDef {
    std::vector<uint8_t> opcode;
    std::vector<OpSpec> ops;
};

// The VAX Architecture Reference Manual's instruction set: opcode bytes in instruction-stream
// order (an FD-prefixed opcode is FD then the second byte) and each operand's access type and
// data type, from each instruction's "Format" line.
const std::unordered_map<std::string, InstrDef> &instructionTable() {
    static const std::unordered_map<std::string, InstrDef> table = [] {
        struct Row {
            const char *name;
            const char *opcode;
            const char *specs;
        };
        static const Row rows[] = {
            // Integer arithmetic and logical
            {"adawi", "58", "rw mw"},
            {"addb2", "80", "rb mb"}, {"addb3", "81", "rb rb wb"}, {"addw2", "a0", "rw mw"}, {"addw3", "a1", "rw rw ww"},
            {"addl2", "c0", "rl ml"}, {"addl3", "c1", "rl rl wl"},
            {"adwc", "d8", "rl ml"},
            {"ashl", "78", "rb rl wl"}, {"ashq", "79", "rb rq wq"},
            {"bicb2", "8a", "rb mb"}, {"bicb3", "8b", "rb rb wb"}, {"bicw2", "aa", "rw mw"}, {"bicw3", "ab", "rw rw ww"},
            {"bicl2", "ca", "rl ml"}, {"bicl3", "cb", "rl rl wl"},
            {"bisb2", "88", "rb mb"}, {"bisb3", "89", "rb rb wb"}, {"bisw2", "a8", "rw mw"}, {"bisw3", "a9", "rw rw ww"},
            {"bisl2", "c8", "rl ml"}, {"bisl3", "c9", "rl rl wl"},
            {"bitb", "93", "rb rb"}, {"bitw", "b3", "rw rw"}, {"bitl", "d3", "rl rl"},
            {"clrb", "94", "wb"}, {"clrw", "b4", "ww"}, {"clrl", "d4", "wl"}, {"clrq", "7c", "wq"}, {"clro", "fd7c", "wo"},
            {"cmpb", "91", "rb rb"}, {"cmpw", "b1", "rw rw"}, {"cmpl", "d1", "rl rl"},
            {"cvtbw", "99", "rb ww"}, {"cvtbl", "98", "rb wl"}, {"cvtwb", "33", "rw wb"}, {"cvtwl", "32", "rw wl"},
            {"cvtlb", "f6", "rl wb"}, {"cvtlw", "f7", "rl ww"},
            {"decb", "97", "mb"}, {"decw", "b7", "mw"}, {"decl", "d7", "ml"},
            {"divb2", "86", "rb mb"}, {"divb3", "87", "rb rb wb"}, {"divw2", "a6", "rw mw"}, {"divw3", "a7", "rw rw ww"},
            {"divl2", "c6", "rl ml"}, {"divl3", "c7", "rl rl wl"},
            {"ediv", "7b", "rl rq wl wl"}, {"emul", "7a", "rl rl rl wq"},
            {"incb", "96", "mb"}, {"incw", "b6", "mw"}, {"incl", "d6", "ml"},
            {"mcomb", "92", "rb wb"}, {"mcomw", "b2", "rw ww"}, {"mcoml", "d2", "rl wl"},
            {"mnegb", "8e", "rb wb"}, {"mnegw", "ae", "rw ww"}, {"mnegl", "ce", "rl wl"},
            {"movb", "90", "rb wb"}, {"movw", "b0", "rw ww"}, {"movl", "d0", "rl wl"}, {"movq", "7d", "rq wq"},
            {"movo", "fd7d", "ro wo"},
            {"movzbw", "9b", "rb ww"}, {"movzbl", "9a", "rb wl"}, {"movzwl", "3c", "rw wl"},
            {"mulb2", "84", "rb mb"}, {"mulb3", "85", "rb rb wb"}, {"mulw2", "a4", "rw mw"}, {"mulw3", "a5", "rw rw ww"},
            {"mull2", "c4", "rl ml"}, {"mull3", "c5", "rl rl wl"},
            {"pushl", "dd", "rl"},
            {"rotl", "9c", "rb rl wl"},
            {"sbwc", "d9", "rl ml"},
            {"subb2", "82", "rb mb"}, {"subb3", "83", "rb rb wb"}, {"subw2", "a2", "rw mw"}, {"subw3", "a3", "rw rw ww"},
            {"subl2", "c2", "rl ml"}, {"subl3", "c3", "rl rl wl"},
            {"tstb", "95", "rb"}, {"tstw", "b5", "rw"}, {"tstl", "d5", "rl"},
            {"xorb2", "8c", "rb mb"}, {"xorb3", "8d", "rb rb wb"}, {"xorw2", "ac", "rw mw"}, {"xorw3", "ad", "rw rw ww"},
            {"xorl2", "cc", "rl ml"}, {"xorl3", "cd", "rl rl wl"},
            // Address
            {"movab", "9e", "ab wl"}, {"movaw", "3e", "aw wl"}, {"moval", "de", "al wl"}, {"movaf", "de", "af wl"},
            {"movaq", "7e", "aq wl"}, {"movad", "7e", "ad wl"}, {"movag", "7e", "ag wl"}, {"movah", "fd7e", "ah wl"},
            {"movao", "fd7e", "ao wl"},
            {"pushab", "9f", "ab"}, {"pushaw", "3f", "aw"}, {"pushal", "df", "al"}, {"pushaf", "df", "af"},
            {"pushaq", "7f", "aq"}, {"pushad", "7f", "ad"}, {"pushag", "7f", "ag"}, {"pushah", "fd7f", "ah"},
            {"pushao", "fd7f", "ao"},
            // Variable-length bit field
            {"cmpv", "ec", "rl rb vb rl"}, {"cmpzv", "ed", "rl rb vb rl"},
            {"extv", "ee", "rl rb vb wl"}, {"extzv", "ef", "rl rb vb wl"},
            {"ffc", "eb", "rl rb vb wl"}, {"ffs", "ea", "rl rb vb wl"},
            {"insv", "f0", "rl rl rb vb"},
            // Control
            {"acbb", "9d", "rb rb mb bw"}, {"acbw", "3d", "rw rw mw bw"}, {"acbl", "f1", "rl rl ml bw"},
            {"acbf", "4f", "rf rf mf bw"}, {"acbd", "6f", "rd rd md bw"}, {"acbg", "fd4f", "rg rg mg bw"},
            {"acbh", "fd6f", "rh rh mh bw"},
            {"aobleq", "f3", "rl ml bb"}, {"aoblss", "f2", "rl ml bb"},
            {"bneq", "12", "bb"}, {"bnequ", "12", "bb"}, {"beql", "13", "bb"}, {"beqlu", "13", "bb"},
            {"bgtr", "14", "bb"}, {"bleq", "15", "bb"}, {"bgeq", "18", "bb"}, {"blss", "19", "bb"},
            {"bgtru", "1a", "bb"}, {"blequ", "1b", "bb"}, {"bvc", "1c", "bb"}, {"bvs", "1d", "bb"},
            {"bgequ", "1e", "bb"}, {"bcc", "1e", "bb"}, {"blssu", "1f", "bb"}, {"bcs", "1f", "bb"},
            {"bbs", "e0", "rl vb bb"}, {"bbc", "e1", "rl vb bb"}, {"bbss", "e2", "rl vb bb"}, {"bbcs", "e3", "rl vb bb"},
            {"bbsc", "e4", "rl vb bb"}, {"bbcc", "e5", "rl vb bb"}, {"bbssi", "e6", "rl vb bb"}, {"bbcci", "e7", "rl vb bb"},
            {"blbs", "e8", "rl bb"}, {"blbc", "e9", "rl bb"},
            {"brb", "11", "bb"}, {"brw", "31", "bw"}, {"bsbb", "10", "bb"}, {"bsbw", "30", "bw"},
            {"caseb", "8f", "rb rb rb"}, {"casew", "af", "rw rw rw"}, {"casel", "cf", "rl rl rl"},
            {"jmp", "17", "ab"}, {"jsb", "16", "ab"}, {"rsb", "05", ""},
            {"sobgeq", "f4", "ml bb"}, {"sobgtr", "f5", "ml bb"},
            // Procedure call
            {"callg", "fa", "ab ab"}, {"calls", "fb", "rl ab"}, {"ret", "04", ""},
            // Miscellaneous
            {"bicpsw", "b9", "rw"}, {"bispsw", "b8", "rw"}, {"bpt", "03", ""}, {"halt", "00", ""},
            {"index", "0a", "rl rl rl rl rl wl"}, {"movpsl", "dc", "wl"}, {"nop", "01", ""},
            {"popr", "ba", "rw"}, {"pushr", "bb", "rw"}, {"xfc", "fc", ""},
            // Queue
            {"insqhi", "5c", "ab aq"}, {"insqti", "5d", "ab aq"}, {"insque", "0e", "ab ab"},
            {"remqhi", "5e", "aq wl"}, {"remqti", "5f", "aq wl"}, {"remque", "0f", "ab wl"},
            // Floating point
            {"addf2", "40", "rf mf"}, {"addf3", "41", "rf rf wf"}, {"addd2", "60", "rd md"}, {"addd3", "61", "rd rd wd"},
            {"addg2", "fd40", "rg mg"}, {"addg3", "fd41", "rg rg wg"}, {"addh2", "fd60", "rh mh"}, {"addh3", "fd61", "rh rh wh"},
            {"subf2", "42", "rf mf"}, {"subf3", "43", "rf rf wf"}, {"subd2", "62", "rd md"}, {"subd3", "63", "rd rd wd"},
            {"subg2", "fd42", "rg mg"}, {"subg3", "fd43", "rg rg wg"}, {"subh2", "fd62", "rh mh"}, {"subh3", "fd63", "rh rh wh"},
            {"mulf2", "44", "rf mf"}, {"mulf3", "45", "rf rf wf"}, {"muld2", "64", "rd md"}, {"muld3", "65", "rd rd wd"},
            {"mulg2", "fd44", "rg mg"}, {"mulg3", "fd45", "rg rg wg"}, {"mulh2", "fd64", "rh mh"}, {"mulh3", "fd65", "rh rh wh"},
            {"divf2", "46", "rf mf"}, {"divf3", "47", "rf rf wf"}, {"divd2", "66", "rd md"}, {"divd3", "67", "rd rd wd"},
            {"divg2", "fd46", "rg mg"}, {"divg3", "fd47", "rg rg wg"}, {"divh2", "fd66", "rh mh"}, {"divh3", "fd67", "rh rh wh"},
            {"clrf", "d4", "wf"}, {"clrd", "7c", "wd"}, {"clrg", "7c", "wg"}, {"clrh", "fd7c", "wh"},
            {"cmpf", "51", "rf rf"}, {"cmpd", "71", "rd rd"}, {"cmpg", "fd51", "rg rg"}, {"cmph", "fd71", "rh rh"},
            {"cvtbf", "4c", "rb wf"}, {"cvtwf", "4d", "rw wf"}, {"cvtlf", "4e", "rl wf"},
            {"cvtbd", "6c", "rb wd"}, {"cvtwd", "6d", "rw wd"}, {"cvtld", "6e", "rl wd"},
            {"cvtbg", "fd4c", "rb wg"}, {"cvtwg", "fd4d", "rw wg"}, {"cvtlg", "fd4e", "rl wg"},
            {"cvtbh", "fd6c", "rb wh"}, {"cvtwh", "fd6d", "rw wh"}, {"cvtlh", "fd6e", "rl wh"},
            {"cvtfb", "48", "rf wb"}, {"cvtfw", "49", "rf ww"}, {"cvtfl", "4a", "rf wl"}, {"cvtrfl", "4b", "rf wl"},
            {"cvtdb", "68", "rd wb"}, {"cvtdw", "69", "rd ww"}, {"cvtdl", "6a", "rd wl"}, {"cvtrdl", "6b", "rd wl"},
            {"cvtgb", "fd48", "rg wb"}, {"cvtgw", "fd49", "rg ww"}, {"cvtgl", "fd4a", "rg wl"}, {"cvtrgl", "fd4b", "rg wl"},
            {"cvthb", "fd68", "rh wb"}, {"cvthw", "fd69", "rh ww"}, {"cvthl", "fd6a", "rh wl"}, {"cvtrhl", "fd6b", "rh wl"},
            {"cvtfd", "56", "rf wd"}, {"cvtfg", "fd99", "rf wg"}, {"cvtfh", "fd98", "rf wh"},
            {"cvtdf", "76", "rd wf"}, {"cvtdh", "fd32", "rd wh"},
            {"cvtgf", "fd33", "rg wf"}, {"cvtgh", "fd56", "rg wh"},
            {"cvthf", "fdf6", "rh wf"}, {"cvthd", "fdf7", "rh wd"}, {"cvthg", "fd76", "rh wg"},
            {"emodf", "54", "rf rb rf wl wf"}, {"emodd", "74", "rd rb rd wl wd"},
            {"emodg", "fd54", "rg rw rg wl wg"}, {"emodh", "fd74", "rh rw rh wl wh"},
            {"mnegf", "52", "rf wf"}, {"mnegd", "72", "rd wd"}, {"mnegg", "fd52", "rg wg"}, {"mnegh", "fd72", "rh wh"},
            {"movf", "50", "rf wf"}, {"movd", "70", "rd wd"}, {"movg", "fd50", "rg wg"}, {"movh", "fd70", "rh wh"},
            {"polyf", "55", "rf rw ab"}, {"polyd", "75", "rd rw ab"}, {"polyg", "fd55", "rg rw ab"}, {"polyh", "fd75", "rh rw ab"},
            {"tstf", "53", "rf"}, {"tstd", "73", "rd"}, {"tstg", "fd53", "rg"}, {"tsth", "fd73", "rh"},
            // Character string
            {"cmpc3", "29", "rw ab ab"}, {"cmpc5", "2d", "rw ab rb rw ab"}, {"locc", "3a", "rb rw ab"},
            {"matchc", "39", "rw ab rw ab"}, {"movc3", "28", "rw ab ab"}, {"movc5", "2c", "rw ab rb rw ab"},
            {"movtc", "2e", "rw ab rb ab rw ab"}, {"movtuc", "2f", "rw ab rb ab rw ab"},
            {"scanc", "2a", "rw ab ab rb"}, {"skpc", "3b", "rb rw ab"}, {"spanc", "2b", "rw ab ab rb"},
            {"crc", "0b", "ab rl rw ab"},
            // Decimal string
            {"addp4", "20", "rw ab rw ab"}, {"addp6", "21", "rw ab rw ab rw ab"},
            {"ashp", "f8", "rb rw ab rb rw ab"},
            {"cmpp3", "35", "rw ab ab"}, {"cmpp4", "37", "rw ab rw ab"},
            {"cvtlp", "f9", "rl rw ab"}, {"cvtpl", "36", "rw ab wl"},
            {"cvtps", "08", "rw ab rw ab"}, {"cvtsp", "09", "rw ab rw ab"},
            {"cvtpt", "24", "rw ab ab rw ab"}, {"cvttp", "26", "rw ab ab rw ab"},
            {"divp", "27", "rw ab rw ab rw ab"}, {"mulp", "25", "rw ab rw ab rw ab"},
            {"movp", "34", "rw ab ab"},
            {"subp4", "22", "rw ab rw ab"}, {"subp6", "23", "rw ab rw ab rw ab"},
            {"editpc", "38", "rw ab ab ab"},
            // Operating system
            {"chmk", "bc", "rw"}, {"chme", "bd", "rw"}, {"chms", "be", "rw"}, {"chmu", "bf", "rw"},
            {"ldpctx", "06", ""}, {"svpctx", "07", ""},
            {"mfpr", "db", "rl wl"}, {"mtpr", "da", "rl rl"},
            {"prober", "0c", "rb rw ab"}, {"probew", "0d", "rb rw ab"},
            {"rei", "02", ""},
        };
        std::unordered_map<std::string, InstrDef> t;
        for (const Row &r : rows) {
            InstrDef def;
            std::string op = r.opcode;
            for (size_t i = 0; i + 1 < op.size(); i += 2) {
                def.opcode.push_back(static_cast<uint8_t>(std::stoul(op.substr(i, 2), nullptr, 16)));
            }
            std::string s = r.specs;
            for (size_t i = 0; i + 1 < s.size(); i += 3) def.ops.push_back({s[i], s[i + 1]});
            t[r.name] = std::move(def);
        }
        return t;
    }();
    return table;
}

// A `j<cc>` pseudo-instruction's inverse byte-displacement branch opcode.
const std::unordered_map<std::string, uint8_t> &invertedBranch() {
    static const std::unordered_map<std::string, uint8_t> table = {
        {"jeql", 0x12},   // bneq
        {"jneq", 0x13},   // beql
        {"jgtr", 0x15},   // bleq
        {"jleq", 0x14},   // bgtr
        {"jgeq", 0x19},   // blss
        {"jlss", 0x18},   // bgeq
        {"jgtru", 0x1B},  // blequ
        {"jlequ", 0x1A},  // bgtru
        {"jgequ", 0x1F},  // blssu
        {"jlssu", 0x1E},  // bgequ
    };
    return table;
}

// VAX vector-processor instructions (a later extension of the architecture), which this
// target doesn't model.
bool isVectorMnemonic(const std::string &m) {
    static const char *const names[] = {"vldl",   "vldq",   "vstl",   "vstq",   "vgathl", "vgathq", "vscatl",
                                        "vscatq", "vvaddl", "vsaddl", "vvsubl", "vssubl", "vvmull", "vsmull",
                                        "vvaddf", "vsaddf", "vvaddd", "vvaddg", "mtvp",   "mfvp",   "vsync",
                                        "iota",   "vvmerge", "vsmerge"};
    for (const char *n : names) {
        if (m == n) return true;
    }
    return false;
}

constexpr uint8_t kOpBrw = 0x31;

int sizeOf(char type) {
    switch (type) {
        case 'b': return 1;
        case 'w': return 2;
        case 'l':
        case 'f': return 4;
        case 'q':
        case 'd':
        case 'g': return 8;
        default: return 16;  // o, h
    }
}

bool isFloatType(char type) { return type == 'f' || type == 'd' || type == 'g' || type == 'h'; }

// --- Two-pass assembly ----------------------------------------------------------------------

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

struct Symbol {
    int64_t value = 0;
    bool isLabel = false;
};

class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        stage_ = 2;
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
        choiceIdx_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                throw std::runtime_error("VaxAssembler: " + withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    uint32_t here() const { return orgBase_ + offset_; }

    void define(const std::string &name, int64_t value, bool isLabel) {
        if (defined_.count(name)) fail("'" + name + "' is defined more than once");
        defined_[name] = true;
        symbols_[name] = {value, isLabel};
    }

    // A size or mode chosen on pass 1 and replayed on pass 2, so every instruction keeps the
    // same length (and every label the same address) across both passes.
    int choose(int pass1Choice) {
        if (stage_ == 1) {
            choices_.push_back(pass1Choice);
            return pass1Choice;
        }
        return choices_.at(choiceIdx_++);
    }

    void processLine(const Line &line) {
        instrStart_ = here();
        for (const auto &lbl : line.labels) define(lbl, here(), true);
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                Value v = eval(line.expr);
                if (stage_ == 2 && allowExternal_ && !v.absolute() && !(v.local == 1 && v.extSign == 0)) {
                    fail("'" + line.equateName + "' must be a number or an address in this object");
                }
                define(line.equateName, v.v, v.local == 1);
                return;
            }
            case Line::Org: {
                Value v = eval(line.expr);
                if (!v.known && stage_ == 2) fail("'org' needs a value known when it's reached");
                if (v.v < 0 || v.v > 0xFFFFFFFFll) fail("'org' address " + std::to_string(v.v) + " is outside 32 bits");
                if (offset_ != 0) fail("'org' must come before the first byte");
                orgBase_ = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Dw:
                for (const auto &e : line.data) emitAbs32(eval(e), "data longword");
                return;
            case Line::Dh:
                for (const auto &e : line.data) emitPlain(eval(e), 2, "data word");
                return;
            case Line::Db:
                for (const auto &e : line.data) emitPlain(eval(e), 1, "data byte");
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({here(), line.debugLine});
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
                r.localBase = instrStart_;
                return r;
            case Node::Sym: {
                auto it = symbols_.find(n->sym);
                if (it != symbols_.end()) {
                    r.v = it->second.value;
                    if (it->second.isLabel) {
                        r.local = 1;
                        r.localSym = n->sym;
                        r.localBase = it->second.value;
                    }
                    // A symbol defined later in this pass is still a forward reference on pass 1.
                    if (stage_ == 1 && !defined_.count(n->sym)) r.known = false;
                    return r;
                }
                if (stage_ == 1) {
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
                    a.localBase = -a.localBase;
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
                    out.localBase = a.localBase + sign * b.localBase;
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
                            if (out.known) fail("division by zero in an expression");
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
        if (stage_ == 2 && allowExternal_ && !v.absolute()) fail(what + " needs plain numbers, not addresses");
    }

    // In a whole-program image every label is a plain number; in an object file only a value
    // with no label or undefined symbol in it is.
    bool isNumber(const Value &v) const { return !allowExternal_ || v.absolute(); }

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }
    void emitLE(uint64_t v, int n) {
        for (int i = 0; i < n; i++) emit8(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
    }

    static void checkRange(int64_t v, int n, const std::string &what) {
        int64_t lo = n == 1 ? -128 : n == 2 ? -32768 : INT32_MIN;
        int64_t hi = n == 1 ? 255 : n == 2 ? 65535 : 0xFFFFFFFFll;
        if (v < lo || v > hi) {
            fail(what + " " + std::to_string(v) + " doesn't fit in " + (n == 1 ? "a byte" : n == 2 ? "a word" : "a longword"));
        }
    }

    // A 1- or 2-byte data value: a number only (a label difference counts as one).
    void emitPlain(const Value &v, int n, const std::string &what) {
        if (stage_ == 2) {
            if (!isNumber(v)) fail("a " + what + " can't hold a relocatable address");
            checkRange(v.v, n, what);
        }
        emitLE(static_cast<uint64_t>(v.v), n);
    }

    // A 32-bit field holding a value or an absolute address. In object mode a label gets a ".."
    // base-shift relocation and an undefined symbol one naming it, with any constant left in the
    // field as the addend.
    void emitAbs32(const Value &v, const std::string &what) {
        if (stage_ == 2) {
            if (allowExternal_) {
                bool relocatable = (v.local == 1 && v.extSign == 0) || (v.local == 0 && v.extSign == 1);
                if (!v.absolute() && !relocatable) fail("this " + what + " can't be relocated");
                if (v.local == 1) relocations_.push_back({offset_, "..", kVaxRelocAbs32});
                if (v.extSign == 1) relocations_.push_back({offset_, v.ext, kVaxRelocAbs32});
            }
            if (isNumber(v)) checkRange(v.v, 4, what);
        }
        emitLE(static_cast<uint64_t>(v.v), 4);
    }

    static std::string where(const Operand &op, const std::string &m, size_t i) {
        return "operand " + std::to_string(i + 1) + " of '" + m + "' ('" + op.text + "')";
    }

    // Size in bytes of the smallest signed displacement holding `d`.
    static int dispSize(int64_t d) {
        if (d >= -128 && d <= 127) return 1;
        if (d >= -32768 && d <= 32767) return 2;
        return 4;
    }

    static int forcedSize(char force) { return force == 'B' ? 1 : force == 'W' ? 2 : force == 'L' ? 4 : 0; }

    void emitDisp(int64_t d, int n, const std::string &what) {
        if (stage_ == 2) {
            bool fits = n == 1 ? (d >= -128 && d <= 127) : n == 2 ? (d >= -32768 && d <= 32767) : (d >= INT32_MIN && d <= 0xFFFFFFFFll);
            if (!fits) fail(what + ": displacement " + std::to_string(d) + " doesn't fit in " + (n == 1 ? "a byte (B^)" : n == 2 ? "a word (W^)" : "a longword"));
        }
        emitLE(static_cast<uint64_t>(d), n);
    }

    static uint8_t modeFor(int n, bool deferred) {
        uint8_t mode = n == 1 ? 0xA0 : n == 2 ? 0xC0 : 0xE0;
        return static_cast<uint8_t>(deferred ? mode + 0x10 : mode);
    }

    // Displacement and displacement-deferred mode off a general register (or an explicit
    // numeric displacement off PC).
    void encodeDisp(const Operand &op, const std::string &what) {
        Value v = eval(op.expr);
        bool deferred = op.kind == Operand::DispDef;
        int forced = forcedSize(op.force);
        int n = choose(forced ? forced : (v.known && isNumber(v)) ? dispSize(v.v) : 4);
        emit8(static_cast<uint8_t>(modeFor(n, deferred) | op.reg));
        if (n == 4) {
            emitAbs32(v, what + " displacement");
            return;
        }
        if (stage_ == 2 && !isNumber(v)) fail(what + ": a relocatable displacement needs a longword (L^)");
        emitDisp(v.v, n, what);
    }

    // PC relative and PC relative deferred mode: the displacement from the end of the
    // displacement field to the target. In an object file a symbolic longword target is
    // relocated (the field holds the constant addend), so it stays right wherever the linker
    // places either end.
    void encodeRel(const Operand &op, const std::string &what) {
        Value v = eval(op.expr);
        bool deferred = op.kind == Operand::RelDef;
        int forced = forcedSize(op.force);
        int n = forced;
        if (!n) {
            if (!allowExternal_ && v.known) {
                n = 1;
                while (n < 4 && dispSize(v.v - static_cast<int64_t>(here() + 1 + static_cast<uint32_t>(n))) > n) n *= 2;
            } else {
                n = 4;
            }
        }
        n = choose(n);
        emit8(static_cast<uint8_t>(modeFor(n, deferred) | 15));
        int64_t next = static_cast<int64_t>(here()) + n;
        if (stage_ == 2 && allowExternal_) {
            if (v.absolute()) fail(what + ": a PC-relative operand needs an address in this program, not a number (use @#)");
            bool external = v.extSign == 1 && v.local == 0;
            bool label = v.local == 1 && v.extSign == 0;
            if (!external && !label) fail(what + ": this address can't be relocated");
            if (n == 4 && (external || !v.localSym.empty())) {
                relocations_.push_back({offset_, external ? v.ext : v.localSym, kVaxRelocRel32});
                emitLE(static_cast<uint64_t>(external ? v.v : v.v - v.localBase), 4);
                return;
            }
            if (external) fail(what + ": a reference to another object needs a longword displacement (L^)");
        }
        emitDisp(v.v - next, n, what);
    }

    // An immediate operand's floating value: a decimal constant or an integer expression.
    Decimal floatValue(const Operand &op, const std::string &what, bool *known) {
        *known = true;
        if (!op.floatText.empty()) return parseDecimal(op.floatText);
        Value v = eval(op.expr);
        *known = v.known;
        if (stage_ == 2 && !isNumber(v)) fail(what + ": a floating immediate needs a numeric constant");
        return decimalOf(v.v);
    }

    void encodeImmediate(const Operand &op, OpSpec spec, const std::string &what) {
        if (spec.access == 'm' || spec.access == 'w') fail(what + ": an immediate can't be a modify or write operand");
        int size = sizeOf(spec.type);
        if (isFloatType(spec.type)) {
            bool known = false;
            Decimal fv = floatValue(op, what, &known);
            int lit = known ? floatLiteral(fv) : -1;
            bool literal = choose(op.force == 'S' || (op.force != 'I' && lit >= 0 && spec.access == 'r')) != 0;
            if (literal) {
                if (spec.access != 'r') fail(what + ": a short literal can only be a read operand");
                if (stage_ == 2 && floatLiteral(fv) < 0) fail(what + ": " + trim(op.text) + " isn't one of the 64 floating short-literal values");
                emit8(static_cast<uint8_t>(std::max(0, floatLiteral(fv))));
                return;
            }
            emit8(0x8F);
            for (uint8_t b : encodeFloat(fv, spec.type)) emit8(b);
            return;
        }
        if (!op.floatText.empty()) fail(what + ": a floating constant needs a floating-point operand");
        Value v = eval(op.expr);
        bool small = v.known && isNumber(v) && v.v >= 0 && v.v <= 63;
        bool literal = choose(op.force == 'S' || (op.force != 'I' && small && spec.access == 'r')) != 0;
        if (literal) {
            if (spec.access != 'r') fail(what + ": a short literal can only be a read operand");
            if (stage_ == 2) {
                if (!isNumber(v)) fail(what + ": a short literal can't hold an address");
                if (v.v < 0 || v.v > 63) fail(what + ": short literal " + std::to_string(v.v) + " is outside 0..63");
            }
            emit8(static_cast<uint8_t>(v.v & 0x3F));
            return;
        }
        emit8(0x8F);
        if (size == 4) {
            emitAbs32(v, what + " immediate");
            return;
        }
        if (stage_ == 2 && !isNumber(v)) fail(what + ": only a longword immediate can hold an address");
        if (size <= 2) {
            if (stage_ == 2) checkRange(v.v, size, what + " immediate");
            emitLE(static_cast<uint64_t>(v.v), size);
            return;
        }
        emitLE(static_cast<uint64_t>(v.v), 8);
        if (size == 16) emitLE(v.v < 0 ? ~uint64_t{0} : 0, 8);
    }

    // One general operand specifier, with its index prefix if it has one.
    void encodeOperand(const Operand &op, OpSpec spec, const std::string &m, size_t i) {
        std::string what = where(op, m, i);
        if (op.index >= 0) {
            if (op.kind == Operand::Reg) fail(what + ": a register can't be indexed");
            if (op.kind == Operand::Imm) fail(what + ": a literal or immediate can't be indexed");
            if (op.index == 15) fail(what + ": PC can't be an index register");
            bool modifiesBase = op.kind == Operand::AutoInc || op.kind == Operand::AutoIncDef || op.kind == Operand::AutoDec;
            if (modifiesBase && op.reg == op.index) fail(what + ": the index register can't be the base register it modifies");
            emit8(static_cast<uint8_t>(0x40 | op.index));
        }
        switch (op.kind) {
            case Operand::Reg: {
                if (spec.access == 'a') fail(what + ": a register has no address");
                if (op.reg == 15) fail(what + ": PC can't be used in register mode");
                int size = sizeOf(spec.type);
                if (size == 8 && op.reg == 14) fail(what + ": SP can't hold a quadword-sized operand (it would need SP and PC)");
                if (size == 16 && op.reg >= 12) fail(what + ": an octaword-sized operand needs four registers starting at r11 or below");
                emit8(static_cast<uint8_t>(0x50 | op.reg));
                return;
            }
            case Operand::RegDef:
                if (op.reg == 15) fail(what + ": PC can't be used in register deferred mode");
                emit8(static_cast<uint8_t>(0x60 | op.reg));
                return;
            case Operand::AutoDec:
                if (op.reg == 15) fail(what + ": PC can't be used in autodecrement mode");
                emit8(static_cast<uint8_t>(0x70 | op.reg));
                return;
            case Operand::AutoInc:
                if (op.reg == 15) fail(what + ": write an immediate as '#value', not '(pc)+'");
                emit8(static_cast<uint8_t>(0x80 | op.reg));
                return;
            case Operand::AutoIncDef:
                if (op.reg == 15) fail(what + ": write an absolute address as '@#address', not '@(pc)+'");
                emit8(static_cast<uint8_t>(0x90 | op.reg));
                return;
            case Operand::Disp:
            case Operand::DispDef:
                encodeDisp(op, what);
                return;
            case Operand::Imm:
                encodeImmediate(op, spec, what);
                return;
            case Operand::Abs:
                emit8(0x9F);
                emitAbs32(eval(op.expr), what + " address");
                return;
            case Operand::Rel:
            case Operand::RelDef:
                encodeRel(op, what);
                return;
        }
    }

    // A branch displacement of `n` bytes to a label, from the end of the displacement field.
    void encodeBranch(const Operand &op, int n, const std::string &m, size_t i) {
        std::string what = where(op, m, i);
        if (op.kind != Operand::Rel || op.index >= 0 || op.force) fail(what + ": a branch target must be a plain label");
        Value v = eval(op.expr);
        int64_t rel = v.v - static_cast<int64_t>(here() + static_cast<uint32_t>(n));
        if (stage_ == 2) {
            if (allowExternal_ && !(v.local == 1 && v.extSign == 0)) fail(what + ": a branch target must be a label in this object");
            int64_t lo = n == 1 ? -128 : -32768, hi = n == 1 ? 127 : 32767;
            if (rel < lo || rel > hi) {
                fail(what + ": branch target is out of range (" + std::to_string(rel) + " bytes; " + std::to_string(lo) + ".." +
                     std::to_string(hi) + ")");
            }
        }
        emitLE(static_cast<uint64_t>(rel), n);
    }

    void requireCount(const std::vector<Operand> &ops, size_t n, const std::string &m) {
        if (ops.size() == n) return;
        if (n == 0) fail("'" + m + "' takes no operand");
        fail("'" + m + "' takes " + std::to_string(n) + (n == 1 ? " operand" : " operands") + ", not " + std::to_string(ops.size()));
    }

    void encodeInstr(const std::string &m, const std::vector<Operand> &ops) {
        if (m == "jbr") {
            requireCount(ops, 1, m);
            emit8(kOpBrw);
            encodeBranch(ops[0], 2, m, 0);
            return;
        }
        if (auto it = invertedBranch().find(m); it != invertedBranch().end()) {
            requireCount(ops, 1, m);
            emit8(it->second);
            emit8(3);  // skips the 3-byte brw below
            emit8(kOpBrw);
            encodeBranch(ops[0], 2, m, 0);
            return;
        }
        if (m == "bugw" || m == "bugl") {
            requireCount(ops, 1, m);
            if (ops[0].kind != Operand::Rel || ops[0].index >= 0 || ops[0].force) {
                fail("'" + m + "' takes a message identifier number, not '" + ops[0].text + "'");
            }
            Value v = eval(ops[0].expr);
            emit8(0xFF);
            emit8(m == "bugw" ? 0xFE : 0xFD);
            emitPlain(v, m == "bugw" ? 2 : 4, "'" + m + "' message identifier");
            return;
        }
        auto it = instructionTable().find(m);
        if (it == instructionTable().end()) {
            if (isVectorMnemonic(m)) fail("'" + m + "' is a VAX vector-processor instruction, which this target doesn't model");
            fail("unknown instruction '" + m + "'");
        }
        const InstrDef &def = it->second;
        requireCount(ops, def.ops.size(), m);
        for (uint8_t b : def.opcode) emit8(b);
        for (size_t i = 0; i < ops.size(); i++) {
            const OpSpec &spec = def.ops[i];
            if (spec.access == 'b') {
                encodeBranch(ops[i], spec.type == 'b' ? 1 : 2, m, i);
            } else {
                encodeOperand(ops[i], spec, m, i);
            }
        }
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, Symbol> symbols_;
    std::unordered_map<std::string, bool> defined_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::vector<int> choices_;
    size_t choiceIdx_ = 0;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t instrStart_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kVaxCoffMachine;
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

// Plain-text FILE/SYM/LINE debug map. `symbols` is the codegen's (label, isFunc) list.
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
        throw std::runtime_error("VaxAssembler: " + e.msg);
    }
}

}  // namespace

std::string assembleVax(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleVaxDebugMap(const std::string &asmText, const std::string &sourcePath,
                                const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleVaxObject(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
