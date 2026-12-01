#include "MCS51Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstdint>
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

[[noreturn]] void bad(const std::string &msg) { throw AsmError{msg}; }
[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("MCS51Assembler: " + msg); }

std::string lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

std::string hex4(uint32_t v) {
    static const char *digits = "0123456789ABCDEF";
    std::string s = "0x";
    for (int sh = 12; sh >= 0; sh -= 4) s += digits[(v >> sh) & 0xF];
    return s;
}

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// --- Predefined names ------------------------------------------------------

const std::unordered_map<std::string, uint8_t> &sfrBytes() {
    static const std::unordered_map<std::string, uint8_t> m = {
        {"acc", 0xE0},  {"b", 0xF0},      {"psw", 0xD0},    {"sp", 0x81},   {"dpl", 0x82},  {"dph", 0x83},
        {"p0", 0x80},   {"p1", 0x90},     {"p2", 0xA0},     {"p3", 0xB0},   {"ie", 0xA8},   {"ip", 0xB8},
        {"tcon", 0x88}, {"tmod", 0x89},   {"tl0", 0x8A},    {"tl1", 0x8B},  {"th0", 0x8C},  {"th1", 0x8D},
        {"scon", 0x98}, {"sbuf", 0x99},   {"pcon", 0x87},   {"t2con", 0xC8}, {"rcap2l", 0xCA}, {"rcap2h", 0xCB},
        {"tl2", 0xCC},  {"th2", 0xCD},    {"ar0", 0x00},    {"ar1", 0x01},  {"ar2", 0x02},  {"ar3", 0x03},
        {"ar4", 0x04},  {"ar5", 0x05},    {"ar6", 0x06},    {"ar7", 0x07},
    };
    return m;
}

const std::unordered_map<std::string, uint8_t> &sfrBits() {
    static const std::unordered_map<std::string, uint8_t> m = {
        {"cy", 0xD7},   {"ac", 0xD6},    {"f0", 0xD5},   {"rs1", 0xD4},   {"rs0", 0xD3},  {"ov", 0xD2},
        {"p", 0xD0},    {"ea", 0xAF},    {"et2", 0xAD},  {"es", 0xAC},    {"et1", 0xAB},  {"ex1", 0xAA},
        {"et0", 0xA9},  {"ex0", 0xA8},   {"pt2", 0xBD},  {"ps", 0xBC},    {"pt1", 0xBB},  {"px1", 0xBA},
        {"pt0", 0xB9},  {"px0", 0xB8},   {"tf1", 0x8F},  {"tr1", 0x8E},   {"tf0", 0x8D},  {"tr0", 0x8C},
        {"ie1", 0x8B},  {"it1", 0x8A},   {"ie0", 0x89},  {"it0", 0x88},   {"sm0", 0x9F},  {"sm1", 0x9E},
        {"sm2", 0x9D},  {"ren", 0x9C},   {"tb8", 0x9B},  {"rb8", 0x9A},   {"ti", 0x99},   {"ri", 0x98},
        {"rd", 0xB7},   {"wr", 0xB6},    {"t1", 0xB5},   {"t0", 0xB4},    {"int1", 0xB3}, {"int0", 0xB2},
        {"txd", 0xB1},  {"rxd", 0xB0},   {"tf2", 0xCF},  {"exf2", 0xCE},  {"rclk", 0xCD}, {"tclk", 0xCC},
        {"exen2", 0xCB}, {"tr2", 0xCA},  {"c_t2", 0xC9}, {"cp_rl2", 0xC8}, {"t2", 0x90},  {"t2ex", 0x91},
    };
    return m;
}

bool isRegisterName(const std::string &l) {
    if (l == "a" || l == "ab" || l == "c" || l == "dptr" || l == "pc") return true;
    return l.size() == 2 && l[0] == 'r' && l[1] >= '0' && l[1] <= '7';
}

bool isReservedName(const std::string &name) {
    std::string l = lower(name);
    return isRegisterName(l) || sfrBytes().count(l) || sfrBits().count(l);
}

// --- Expressions -----------------------------------------------------------

struct Tok {
    enum Kind { Num, Ident, Op, Dollar } kind;
    std::string text;
    int64_t value = 0;
};

int64_t parseNumber(const std::string &t) {
    std::string l = lower(t);
    auto digitsIn = [&](const std::string &s, int base) {
        if (s.empty()) bad("malformed number '" + t + "'");
        int64_t v = 0;
        for (char c : s) {
            int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : 99;
            if (d >= base) bad("malformed number '" + t + "'");
            v = v * base + d;
            if (v > 0xFFFFFFFFLL) bad("number '" + t + "' is too large");
        }
        return v;
    };
    if (l.size() > 2 && l[0] == '0' && l[1] == 'x') return digitsIn(l.substr(2), 16);
    if (l.size() > 1 && l.back() == 'h') return digitsIn(l.substr(0, l.size() - 1), 16);
    if (l.size() > 2 && l[0] == '0' && l[1] == 'b') return digitsIn(l.substr(2), 2);
    return digitsIn(l, 10);
}

std::vector<Tok> tokenize(const std::string &s) {
    std::vector<Tok> out;
    size_t i = 0;
    while (i < s.size()) {
        char c = s[i];
        if (c == ' ' || c == '\t') {
            i++;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t j = i;
            while (j < s.size() && isIdentChar(s[j])) j++;
            std::string t = s.substr(i, j - i);
            out.push_back({Tok::Num, t, parseNumber(t)});
            i = j;
        } else if (isIdentStart(c)) {
            size_t j = i;
            while (j < s.size() && isIdentChar(s[j])) j++;
            out.push_back({Tok::Ident, s.substr(i, j - i)});
            i = j;
        } else if (c == '\'') {
            if (i + 2 >= s.size() || s[i + 2] != '\'') bad("malformed character literal");
            out.push_back({Tok::Num, s.substr(i, 3), static_cast<unsigned char>(s[i + 1])});
            i += 3;
        } else if (c == '$') {
            out.push_back({Tok::Dollar, "$"});
            i++;
        } else if (c == '+' || c == '-' || c == '(' || c == ')' || c == '~' || c == '.') {
            out.push_back({Tok::Op, std::string(1, c)});
            i++;
        } else {
            bad(std::string("unexpected character '") + c + "'");
        }
    }
    if (out.empty()) bad("missing expression");
    return out;
}

// A relocatable value: `Code`/`Data` are offsets from this object's own CODE/XDATA base (object
// mode only), `Ext` an undefined symbol the linker resolves. `sym` names the label a `Code` value
// came from, for a relocation that must be made against the label itself.
enum class Rel { Abs, Code, Data, Ext };
struct Val {
    int64_t v = 0;
    Rel rel = Rel::Abs;
    std::string sym;
};

// --- Lines -----------------------------------------------------------------

enum class OpKind { A, AB, C, Dptr, Rn, IndRi, IndDptr, IndADptr, IndAPc, Imm, NotBit, Expr, Str };

struct Operand {
    OpKind kind = OpKind::Expr;
    int reg = 0;
    std::vector<Tok> expr;
    std::string text;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Instr, Xdata, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::string mnemonic;
    std::vector<Operand> operands;
    std::string text;
    int srcLine = 0;
};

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

std::vector<std::string> splitOperands(const std::string &s) {
    std::vector<std::string> out;
    int depth = 0;
    bool quote = false;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"') quote = !quote;
        if (!quote && c == '\'' && i + 2 < s.size() && s[i + 2] == '\'') {
            cur += s.substr(i, 3);
            i += 2;
            continue;
        }
        if (!quote && c == '(') depth++;
        if (!quote && c == ')') depth--;
        if (!quote && depth == 0 && c == ',') {
            out.push_back(trim(cur));
            cur.clear();
            continue;
        }
        cur += c;
    }
    if (quote) bad("unterminated string");
    out.push_back(trim(cur));
    for (const auto &o : out) {
        if (o.empty()) bad("empty operand");
    }
    return out;
}

Operand parseOperand(const std::string &text) {
    Operand op;
    op.text = text;
    std::string l = lower(text);
    if (l == "a") op.kind = OpKind::A;
    else if (l == "ab") op.kind = OpKind::AB;
    else if (l == "c") op.kind = OpKind::C;
    else if (l == "dptr") op.kind = OpKind::Dptr;
    else if (l == "pc") bad("'pc' is only an operand of '@a+pc'");
    else if (l.size() == 2 && l[0] == 'r' && l[1] >= '0' && l[1] <= '7') {
        op.kind = OpKind::Rn;
        op.reg = l[1] - '0';
    } else if (l[0] == '@') {
        std::string r;
        for (char c : l.substr(1)) {
            if (c != ' ' && c != '\t') r += c;
        }
        if (r == "r0" || r == "r1") {
            op.kind = OpKind::IndRi;
            op.reg = r[1] - '0';
        } else if (r == "dptr") {
            op.kind = OpKind::IndDptr;
        } else if (r == "a+dptr") {
            op.kind = OpKind::IndADptr;
        } else if (r == "a+pc") {
            op.kind = OpKind::IndAPc;
        } else {
            bad("invalid indirect operand '" + text + "' (only @r0, @r1, @dptr, @a+dptr and @a+pc exist)");
        }
    } else if (l[0] == '#') {
        op.kind = OpKind::Imm;
        op.expr = tokenize(text.substr(1));
    } else if (l[0] == '/') {
        op.kind = OpKind::NotBit;
        op.expr = tokenize(text.substr(1));
    } else if (l[0] == '"') {
        if (l.size() < 2 || l.back() != '"') bad("unterminated string");
        op.kind = OpKind::Str;
    } else {
        op.kind = OpKind::Expr;
        op.expr = tokenize(text);
    }
    return op;
}

Line parseLine(const std::string &raw) {
    Line line;
    std::string s = trim(stripComment(raw));
    line.text = s;
    for (;;) {
        size_t i = 0;
        if (s.empty() || !isIdentStart(s[0])) break;
        while (i < s.size() && isIdentChar(s[i])) i++;
        size_t j = i;
        while (j < s.size() && (s[j] == ' ' || s[j] == '\t')) j++;
        if (j >= s.size() || s[j] != ':') break;
        std::string name = s.substr(0, i);
        if (isReservedName(name)) bad("'" + name + "' is a predefined name and can't be a label");
        line.labels.push_back(name);
        s = trim(s.substr(j + 1));
    }
    if (s.empty()) return line;

    size_t i = 0;
    while (i < s.size() && (isIdentChar(s[i]) || s[i] == '.')) i++;
    if (i == 0) bad("expected a mnemonic");
    std::string first = s.substr(0, i);
    std::string rest = trim(s.substr(i));

    std::string restLower = lower(rest);
    bool isEquate = (!rest.empty() && rest[0] == '=') ||
                    (restLower.compare(0, 3, "equ") == 0 && (rest.size() == 3 || rest[3] == ' ' || rest[3] == '\t'));
    if (isEquate) {
        if (!isIdentStart(first[0]) || first.find('.') != std::string::npos) bad("bad equate name '" + first + "'");
        if (isReservedName(first)) bad("'" + first + "' is a predefined name and can't be redefined");
        if (!line.labels.empty()) bad("an equate can't also carry a label");
        line.kind = Line::Equate;
        line.equateName = first;
        Operand op;
        op.text = trim(rest.substr(rest[0] == '=' ? 1 : 3));
        op.expr = tokenize(op.text);
        line.operands.push_back(op);
        return line;
    }

    line.mnemonic = lower(first);
    if (!rest.empty()) {
        for (const auto &o : splitOperands(rest)) line.operands.push_back(parseOperand(o));
    }
    if (line.mnemonic == "org") {
        line.kind = Line::Org;
    } else if (line.mnemonic == "xdata") {
        line.kind = Line::Xdata;
    } else if (line.mnemonic == "__line") {
        if (line.operands.size() != 1 || line.operands[0].expr.size() != 1 || line.operands[0].expr[0].kind != Tok::Num) {
            bad("__line takes exactly one bare non-negative number");
        }
        line.kind = Line::DebugLine;
        line.debugLine = static_cast<int>(line.operands[0].expr[0].value);
    } else {
        line.kind = Line::Instr;
    }
    return line;
}

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
}

// `__asmline N` makes the following lines C source lines N, N+1, ...; `__asmline 0` ends it.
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
    uint16_t kind;
};

struct Sym {
    int64_t value;
    Rel rel;
};

// --- Two-pass assembly ----------------------------------------------------
//
// Every instruction's size follows from its mnemonic and operand shapes alone, never from an
// operand's value, so pass 1 only has to collect label addresses for pass 2.
class Assembler {
   public:
    explicit Assembler(bool objectMode) : objectMode_(objectMode) {}

    void run(const std::vector<Line> &lines) {
        for (stage_ = 1; stage_ <= 2; stage_++) {
            bytes_.clear();
            relocations_.clear();
            debugLines_.clear();
            defined_.clear();
            offset_ = 0;
            orgBase_ = 0;
            dataCursor_ = 0;
            for (const auto &line : lines) {
                try {
                    processLine(line);
                } catch (const AsmError &e) {
                    fail(withSourceLine(line.srcLine, line.text, e.msg));
                }
            }
        }
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    std::unordered_map<std::string, uint32_t> codeLabels() const {
        std::unordered_map<std::string, uint32_t> out;
        for (const auto &[name, s] : syms_) {
            if (labelNames_.count(name)) out[name] = static_cast<uint32_t>(s.value);
        }
        return out;
    }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    uint32_t dataSize() const { return dataCursor_; }
    const std::unordered_map<std::string, uint32_t> &dataLabels() const { return dataLabels_; }

   private:
    void define(const std::string &name, int64_t value, Rel rel, bool isLabel) {
        if (!defined_.insert(name).second) bad("symbol '" + name + "' is defined more than once");
        syms_[name] = {value, rel};
        if (isLabel) labelNames_.insert(name);
    }

    void processLine(const Line &line) {
        if (line.kind != Line::Xdata) {
            for (const auto &lbl : line.labels) define(lbl, orgBase_ + offset_, objectMode_ ? Rel::Code : Rel::Abs, true);
        }
        instrStart_ = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                Val v = eval(line.operands[0].expr, false);
                define(line.equateName, v.v, v.rel, false);
                return;
            }
            case Line::Org: {
                if (line.operands.size() != 1 || line.operands[0].kind != OpKind::Expr) bad("'org' needs one address");
                if (offset_ != 0) bad("'org' must come before any code");
                Val v = eval(line.operands[0].expr, false);
                if (v.rel != Rel::Abs || v.v < 0 || v.v > 0xFFFF) bad("'org' needs a fixed address 0-0xFFFF");
                orgBase_ = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
            case Line::Xdata: {
                if (line.operands.size() != 1 || line.operands[0].kind != OpKind::Expr) bad("'xdata' needs one byte count");
                Val v = eval(line.operands[0].expr, false);
                if (v.rel != Rel::Abs || v.v < 0 || v.v > 0x10000) bad("'xdata' needs a fixed byte count");
                for (const auto &lbl : line.labels) {
                    if (!defined_.insert(lbl).second) bad("symbol '" + lbl + "' is defined more than once");
                    dataLabels_[lbl] = dataCursor_;
                }
                dataCursor_ += static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Instr:
                encode(line.mnemonic, line.operands);
                return;
        }
    }

    // --- expression evaluation ------------------------------------------

    Val lookup(const std::string &name, bool bitCtx) {
        if (auto it = syms_.find(name); it != syms_.end()) {
            Val v{it->second.value, it->second.rel, it->second.rel == Rel::Code ? name : ""};
            return v;
        }
        if (auto it = dataLabels_.find(name); it != dataLabels_.end()) {
            return {it->second, objectMode_ ? Rel::Data : Rel::Abs, ""};
        }
        std::string l = lower(name);
        if (auto it = sfrBytes().find(l); it != sfrBytes().end()) return {it->second, Rel::Abs, ""};
        if (bitCtx) {
            if (auto it = sfrBits().find(l); it != sfrBits().end()) return {it->second, Rel::Abs, ""};
        }
        if (isRegisterName(l)) bad("register '" + name + "' can't be used in an expression here");
        if (stage_ == 1) return {0, Rel::Abs, ""};
        if (objectMode_) return {0, Rel::Ext, name};
        bad("undefined symbol '" + name + "'");
    }

    struct Parser {
        Assembler &a;
        const std::vector<Tok> &t;
        size_t i;
        bool bitCtx;

        bool atOp(char c) const { return i < t.size() && t[i].kind == Tok::Op && t[i].text[0] == c; }

        Val primary() {
            if (i >= t.size()) bad("incomplete expression");
            const Tok &k = t[i++];
            if (k.kind == Tok::Num) return {k.value, Rel::Abs, ""};
            if (k.kind == Tok::Dollar) return {a.instrStart_, a.objectMode_ ? Rel::Code : Rel::Abs, ""};
            if (k.kind == Tok::Ident) return a.lookup(k.text, bitCtx && t.size() == 1);
            if (k.text == "(") {
                Val v = sum();
                if (!atOp(')')) bad("missing ')'");
                i++;
                return v;
            }
            bad("unexpected '" + k.text + "'");
        }

        Val unary() {
            if (atOp('-') || atOp('+') || atOp('~')) {
                char c = t[i++].text[0];
                Val v = unary();
                if (c == '+') return v;
                if (v.rel != Rel::Abs) bad("can't negate or complement a relocatable address");
                v.v = c == '-' ? -v.v : ~v.v;
                return v;
            }
            return primary();
        }

        Val sum() {
            Val v = unary();
            while (atOp('+') || atOp('-')) {
                char c = t[i++].text[0];
                Val r = unary();
                if (c == '+') {
                    if (v.rel != Rel::Abs && r.rel != Rel::Abs) bad("can't add two relocatable addresses");
                    if (v.rel == Rel::Abs) {
                        r.v += v.v;
                        v = r;
                    } else {
                        v.v += r.v;
                    }
                } else if (r.rel == Rel::Abs) {
                    v.v -= r.v;
                } else if (v.rel == r.rel && (v.rel == Rel::Code || v.rel == Rel::Data)) {
                    v = {v.v - r.v, Rel::Abs, ""};
                } else {
                    bad("can't subtract a relocatable address from a value in a different space");
                }
            }
            return v;
        }
    };

    Val eval(const std::vector<Tok> &toks, bool bitCtx) {
        Parser p{*this, toks, 0, bitCtx};
        Val v = p.sum();
        if (p.i != toks.size()) bad("unexpected '" + toks[p.i].text + "' in expression");
        return v;
    }

    // --- operand fields ----------------------------------------------------

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_++;
    }

    int64_t absValue(const Val &v, const char *what) {
        if (v.rel == Rel::Abs) return v.v;
        if (v.rel == Rel::Ext) bad("undefined symbol '" + v.sym + "' can't be " + what);
        bad(std::string("a relocatable address can't be ") + what);
    }

    uint8_t direct(const Operand &op) {
        int64_t v = absValue(eval(op.expr, false), "a direct address");
        if (stage_ == 2 && (v < 0 || v > 0xFF)) bad("direct address " + std::to_string(v) + " is out of range 0-255");
        return static_cast<uint8_t>(v);
    }

    uint8_t imm8(const Operand &op) {
        int64_t v = absValue(eval(op.expr, false), "an 8-bit immediate");
        if (stage_ == 2 && (v < -128 || v > 0xFF)) bad("immediate " + std::to_string(v) + " doesn't fit in 8 bits");
        return static_cast<uint8_t>(v);
    }

    // A bit operand: a bit name, a raw bit address 0-255, or `byte.n` on a bit-addressable byte
    // (0x20-0x2F, whose bits are 0x00-0x7F, or an SFR whose address is a multiple of 8).
    uint8_t bit(const Operand &op) {
        const auto &t = op.expr;
        if (t.size() >= 3 && t[t.size() - 2].kind == Tok::Op && t[t.size() - 2].text == "." &&
            t.back().kind == Tok::Num) {
            std::vector<Tok> byteToks(t.begin(), t.end() - 2);
            int64_t n = t.back().value;
            int64_t byte = absValue(eval(byteToks, false), "a bit address");
            if (n > 7) bad("bit number " + std::to_string(n) + " is out of range 0-7");
            if (stage_ == 1) return 0;
            if (byte >= 0x20 && byte <= 0x2F) return static_cast<uint8_t>((byte - 0x20) * 8 + n);
            if (byte >= 0x80 && byte <= 0xFF && byte % 8 == 0) return static_cast<uint8_t>(byte + n);
            bad("byte address " + std::to_string(byte) + " isn't bit-addressable");
        }
        for (const auto &k : t) {
            if (k.kind == Tok::Op && k.text == ".") bad("malformed bit operand '" + op.text + "'");
        }
        if (t.size() == 1 && t[0].kind == Tok::Ident && !syms_.count(t[0].text) &&
            sfrBytes().count(lower(t[0].text)) && !sfrBits().count(lower(t[0].text))) {
            bad("'" + t[0].text + "' is a byte address; name one of its bits as " + t[0].text + ".N");
        }
        int64_t v = absValue(eval(t, true), "a bit address");
        if (stage_ == 2 && (v < 0 || v > 0xFF)) bad("bit address " + std::to_string(v) + " is out of range 0-255");
        return static_cast<uint8_t>(v);
    }

    // A 16-bit big-endian field. In object mode a CODE/XDATA label is relocated against this
    // object's base ("..", "..d") and an undefined symbol against its own name.
    void field16(const Val &v, bool isAddress) {
        if (v.rel == Rel::Abs) {
            if (stage_ == 2 && (v.v < (isAddress ? 0 : -32768) || v.v > 0xFFFF)) {
                bad(std::string(isAddress ? "address " : "immediate ") + std::to_string(v.v) +
                    (isAddress ? " is out of range 0-0xFFFF" : " doesn't fit in 16 bits"));
            }
        } else if (stage_ == 2) {
            const std::string &name = v.rel == Rel::Code ? ".." : v.rel == Rel::Data ? "..d" : v.sym;
            relocations_.push_back({offset_, name, kMCS51RelocAbs16});
        }
        uint16_t f = static_cast<uint16_t>(v.v);
        emit8(static_cast<uint8_t>(f >> 8));
        emit8(static_cast<uint8_t>(f & 0xFF));
    }

    // Signed displacement from the end of the instruction (`rel` is always its last byte).
    void rel8(const Operand &op) {
        if (op.kind != OpKind::Expr) bad("branch target must be an address");
        Val v = eval(op.expr, false);
        if (v.rel == Rel::Ext) bad("branch target '" + v.sym + "' must be defined in this object");
        if (objectMode_ && v.rel != Rel::Code && stage_ == 2) bad("branch target must be a label in this object");
        int64_t disp = v.v - (static_cast<int64_t>(orgBase_) + offset_ + 1);
        if (stage_ == 2 && (disp < -128 || disp > 127)) {
            bad("branch target is " + std::to_string(disp) + " bytes away, outside the -128..127 range");
        }
        emit8(static_cast<uint8_t>(static_cast<int8_t>(stage_ == 2 ? disp : 0)));
    }

    // AJMP/ACALL: the target must share the 2K page of the following instruction's address.
    void addr11(uint8_t opBase, const Operand &op) {
        if (op.kind != OpKind::Expr) bad("target must be an address");
        Val v = eval(op.expr, false);
        int64_t next = static_cast<int64_t>(orgBase_) + offset_ + 2;
        if (v.rel == Rel::Abs || stage_ == 1) {
            if (objectMode_ && v.rel == Rel::Abs && stage_ == 2) {
                bad("a fixed target address can't be reached by an 11-bit jump from relocatable code; use ljmp/lcall");
            }
            if (stage_ == 2 && (v.v < 0 || v.v > 0xFFFF)) bad("address " + std::to_string(v.v) + " is out of range");
            if (stage_ == 2 && (v.v & 0xF800) != (next & 0xF800)) {
                bad("target " + std::to_string(v.v) + " is outside the 2K page of the next instruction (" +
                    std::to_string(next & 0xF800) + "-" + std::to_string((next & 0xF800) + 0x7FF) + ")");
            }
            emit8(static_cast<uint8_t>(((v.v >> 8) & 7) << 5 | opBase));
            emit8(static_cast<uint8_t>(v.v & 0xFF));
            return;
        }
        if (v.rel == Rel::Data) bad("target must be a CODE address");
        if (v.sym.empty()) bad("an 11-bit jump in relocatable code needs a label target");
        int64_t addend = v.rel == Rel::Code ? v.v - syms_.at(v.sym).value : v.v;
        if (addend < 0 || addend > 0x7FF) bad("target offset is out of range for an 11-bit address");
        relocations_.push_back({offset_, v.sym, kMCS51RelocAddr11});
        emit8(static_cast<uint8_t>(((addend >> 8) & 7) << 5 | opBase));
        emit8(static_cast<uint8_t>(addend & 0xFF));
    }

    // --- instructions ------------------------------------------------------

    void encode(const std::string &m, const std::vector<Operand> &o) {
        size_t n = o.size();
        auto count = [&](size_t want) {
            if (n != want) {
                bad("'" + m + "' takes " + std::to_string(want) + " operand" + (want == 1 ? "" : "s") + ", got " +
                    std::to_string(n));
            }
        };
        auto k = [&](size_t i) { return o[i].kind; };

        static const std::unordered_map<std::string, uint8_t> implied = {{"nop", 0x00}, {"ret", 0x22}, {"reti", 0x32}};
        if (auto it = implied.find(m); it != implied.end()) {
            count(0);
            emit8(it->second);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> accOnly = {
            {"rr", 0x03}, {"rrc", 0x13}, {"rl", 0x23}, {"rlc", 0x33}, {"swap", 0xC4}, {"da", 0xD4}};
        if (auto it = accOnly.find(m); it != accOnly.end()) {
            count(1);
            if (k(0) != OpKind::A) bad("'" + m + "' only operates on the accumulator 'a'");
            emit8(it->second);
            return;
        }
        if (m == "mul" || m == "div") {
            count(1);
            if (k(0) != OpKind::AB) bad("'" + m + "' only takes 'ab'");
            emit8(m == "mul" ? 0xA4 : 0x84);
            return;
        }
        if (m == "ajmp" || m == "acall") {
            count(1);
            addr11(m == "ajmp" ? 0x01 : 0x11, o[0]);
            return;
        }
        if (m == "ljmp" || m == "lcall" || m == "call" || m == "jmp") {
            count(1);
            if (m == "jmp" && k(0) == OpKind::IndADptr) {
                emit8(0x73);
                return;
            }
            if (k(0) != OpKind::Expr) badMode(m);
            emit8((m == "ljmp" || m == "jmp") ? 0x02 : 0x12);
            field16(eval(o[0].expr, false), true);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> relOnly = {
            {"jc", 0x40}, {"jnc", 0x50}, {"jz", 0x60}, {"jnz", 0x70}, {"sjmp", 0x80}};
        if (auto it = relOnly.find(m); it != relOnly.end()) {
            count(1);
            emit8(it->second);
            rel8(o[0]);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> bitRel = {{"jbc", 0x10}, {"jb", 0x20}, {"jnb", 0x30}};
        if (auto it = bitRel.find(m); it != bitRel.end()) {
            count(2);
            if (k(0) != OpKind::Expr) badMode(m);
            emit8(it->second);
            emit8(bit(o[0]));
            rel8(o[1]);
            return;
        }
        if (m == "inc" || m == "dec") {
            count(1);
            uint8_t base = m == "inc" ? 0x00 : 0x10;
            switch (k(0)) {
                case OpKind::A: emit8(base + 0x04); return;
                case OpKind::Expr: emit8(base + 0x05); emit8(direct(o[0])); return;
                case OpKind::IndRi: emit8(static_cast<uint8_t>(base + 0x06 + o[0].reg)); return;
                case OpKind::Rn: emit8(static_cast<uint8_t>(base + 0x08 + o[0].reg)); return;
                case OpKind::Dptr:
                    if (m == "inc") {
                        emit8(0xA3);
                        return;
                    }
                    bad("'dec dptr' doesn't exist; only 'inc dptr' does");
                default: badMode(m);
            }
        }
        static const std::unordered_map<std::string, uint8_t> alu = {
            {"add", 0x20}, {"addc", 0x30}, {"orl", 0x40}, {"anl", 0x50}, {"xrl", 0x60}, {"subb", 0x90}};
        if (auto it = alu.find(m); it != alu.end()) {
            count(2);
            uint8_t base = it->second;
            bool logic = m == "orl" || m == "anl" || m == "xrl";
            if (k(0) == OpKind::A) {
                switch (k(1)) {
                    case OpKind::Imm: emit8(base + 0x04); emit8(imm8(o[1])); return;
                    case OpKind::Expr: emit8(base + 0x05); emit8(direct(o[1])); return;
                    case OpKind::IndRi: emit8(static_cast<uint8_t>(base + 0x06 + o[1].reg)); return;
                    case OpKind::Rn: emit8(static_cast<uint8_t>(base + 0x08 + o[1].reg)); return;
                    default: badMode(m);
                }
            }
            if (logic && k(0) == OpKind::Expr) {
                if (k(1) == OpKind::A) {
                    emit8(base + 0x02);
                    emit8(direct(o[0]));
                    return;
                }
                if (k(1) == OpKind::Imm) {
                    emit8(base + 0x03);
                    emit8(direct(o[0]));
                    emit8(imm8(o[1]));
                    return;
                }
                badMode(m);
            }
            if (k(0) == OpKind::C && (m == "orl" || m == "anl")) {
                if (k(1) == OpKind::Expr) {
                    emit8(m == "orl" ? 0x72 : 0x82);
                    emit8(bit(o[1]));
                    return;
                }
                if (k(1) == OpKind::NotBit) {
                    emit8(m == "orl" ? 0xA0 : 0xB0);
                    emit8(bit(o[1]));
                    return;
                }
                badMode(m);
            }
            if (logic) badMode(m);
            bad("'" + m + "' needs the accumulator 'a' as its destination");
        }
        if (m == "mov") {
            count(2);
            encodeMov(o[0], o[1]);
            return;
        }
        if (m == "movc") {
            count(2);
            if (k(0) == OpKind::A && k(1) == OpKind::IndADptr) return emit8(0x93);
            if (k(0) == OpKind::A && k(1) == OpKind::IndAPc) return emit8(0x83);
            bad("'movc' only reads 'a,@a+dptr' or 'a,@a+pc'");
        }
        if (m == "movx") {
            count(2);
            if (k(0) == OpKind::A && k(1) == OpKind::IndDptr) return emit8(0xE0);
            if (k(0) == OpKind::A && k(1) == OpKind::IndRi) return emit8(static_cast<uint8_t>(0xE2 + o[1].reg));
            if (k(0) == OpKind::IndDptr && k(1) == OpKind::A) return emit8(0xF0);
            if (k(0) == OpKind::IndRi && k(1) == OpKind::A) return emit8(static_cast<uint8_t>(0xF2 + o[0].reg));
            bad("'movx' moves between 'a' and external memory at @dptr, @r0 or @r1 only");
        }
        if (m == "push" || m == "pop") {
            count(1);
            if (k(0) == OpKind::A) bad("'" + m + " a' doesn't exist; use '" + m + " acc' (direct address 0xE0)");
            if (k(0) != OpKind::Expr) bad("'" + m + "' only takes a direct address");
            emit8(m == "push" ? 0xC0 : 0xD0);
            emit8(direct(o[0]));
            return;
        }
        if (m == "xch") {
            count(2);
            if (k(0) != OpKind::A) bad("'xch' needs 'a' as its first operand");
            switch (k(1)) {
                case OpKind::Expr: emit8(0xC5); emit8(direct(o[1])); return;
                case OpKind::IndRi: emit8(static_cast<uint8_t>(0xC6 + o[1].reg)); return;
                case OpKind::Rn: emit8(static_cast<uint8_t>(0xC8 + o[1].reg)); return;
                default: badMode(m);
            }
        }
        if (m == "xchd") {
            count(2);
            if (k(0) != OpKind::A || k(1) != OpKind::IndRi) bad("'xchd' only takes 'a,@r0' or 'a,@r1'");
            emit8(static_cast<uint8_t>(0xD6 + o[1].reg));
            return;
        }
        if (m == "clr" || m == "cpl" || m == "setb") {
            count(1);
            uint8_t bitOp = m == "clr" ? 0xC2 : m == "cpl" ? 0xB2 : 0xD2;
            switch (k(0)) {
                case OpKind::A:
                    if (m == "setb") bad("'setb a' doesn't exist; use 'mov a,#0xff' or name a bit as acc.N");
                    emit8(m == "clr" ? 0xE4 : 0xF4);
                    return;
                case OpKind::C: emit8(bitOp + 1); return;
                case OpKind::Expr: emit8(bitOp); emit8(bit(o[0])); return;
                default: badMode(m);
            }
        }
        if (m == "cjne") {
            count(3);
            switch (k(0)) {
                case OpKind::A:
                    if (k(1) == OpKind::Imm) {
                        emit8(0xB4);
                        emit8(imm8(o[1]));
                    } else if (k(1) == OpKind::Expr) {
                        emit8(0xB5);
                        emit8(direct(o[1]));
                    } else {
                        badMode(m);
                    }
                    break;
                case OpKind::IndRi:
                case OpKind::Rn:
                    if (k(1) != OpKind::Imm) bad("'cjne' compares @ri or rn only against an immediate");
                    emit8(static_cast<uint8_t>((k(0) == OpKind::IndRi ? 0xB6 : 0xB8) + o[0].reg));
                    emit8(imm8(o[1]));
                    break;
                default: badMode(m);
            }
            rel8(o[2]);
            return;
        }
        if (m == "djnz") {
            count(2);
            if (k(0) == OpKind::Rn) {
                emit8(static_cast<uint8_t>(0xD8 + o[0].reg));
            } else if (k(0) == OpKind::Expr) {
                emit8(0xD5);
                emit8(direct(o[0]));
            } else {
                bad("'djnz' counts down a register rn or a direct address");
            }
            rel8(o[1]);
            return;
        }
        if (m == "db") {
            if (n == 0) count(1);
            for (const auto &op : o) {
                if (op.kind == OpKind::Str) {
                    for (size_t i = 1; i + 1 < op.text.size(); i++) emit8(static_cast<uint8_t>(op.text[i]));
                } else if (op.kind == OpKind::Expr) {
                    emit8(imm8(op));
                } else {
                    badMode(m);
                }
            }
            return;
        }
        if (m == "dw") {
            if (n == 0) count(1);
            for (const auto &op : o) {
                if (op.kind != OpKind::Expr) badMode(m);
                field16(eval(op.expr, false), false);
            }
            return;
        }
        if (m == "ds") {
            count(1);
            if (k(0) != OpKind::Expr) badMode(m);
            int64_t c = absValue(eval(o[0].expr, false), "a byte count");
            if (c < 0 || c > 0x10000) bad("'ds' byte count is out of range");
            for (int64_t i = 0; i < c; i++) emit8(0);
            return;
        }
        bad("unknown instruction '" + m + "'");
    }

    [[noreturn]] static void badMode(const std::string &m) { bad("invalid addressing mode for '" + m + "'"); }

    void encodeMov(const Operand &d, const Operand &s) {
        switch (d.kind) {
            case OpKind::A:
                switch (s.kind) {
                    case OpKind::Imm: emit8(0x74); emit8(imm8(s)); return;
                    case OpKind::Rn: emit8(static_cast<uint8_t>(0xE8 + s.reg)); return;
                    case OpKind::IndRi: emit8(static_cast<uint8_t>(0xE6 + s.reg)); return;
                    case OpKind::Expr: {
                        uint8_t a = direct(s);
                        if (stage_ == 2 && a == 0xE0) bad("'mov a,acc' isn't a valid instruction");
                        emit8(0xE5);
                        emit8(a);
                        return;
                    }
                    case OpKind::IndDptr:
                    case OpKind::IndADptr:
                        bad("external/code memory isn't reachable by 'mov'; use movx or movc");
                    default: badMode("mov");
                }
            case OpKind::Rn:
                switch (s.kind) {
                    case OpKind::A: emit8(static_cast<uint8_t>(0xF8 + d.reg)); return;
                    case OpKind::Imm: emit8(static_cast<uint8_t>(0x78 + d.reg)); emit8(imm8(s)); return;
                    case OpKind::Expr: emit8(static_cast<uint8_t>(0xA8 + d.reg)); emit8(direct(s)); return;
                    case OpKind::Rn: bad("'mov rn,rn' doesn't exist; move through 'a' or use a direct address (ar0-ar7)");
                    default: badMode("mov");
                }
            case OpKind::IndRi:
                switch (s.kind) {
                    case OpKind::A: emit8(static_cast<uint8_t>(0xF6 + d.reg)); return;
                    case OpKind::Imm: emit8(static_cast<uint8_t>(0x76 + d.reg)); emit8(imm8(s)); return;
                    case OpKind::Expr: emit8(static_cast<uint8_t>(0xA6 + d.reg)); emit8(direct(s)); return;
                    default: badMode("mov");
                }
            case OpKind::Dptr:
                if (s.kind != OpKind::Imm) bad("'mov dptr' only loads a 16-bit immediate '#value'");
                emit8(0x90);
                field16(eval(s.expr, false), false);
                return;
            case OpKind::C:
                if (s.kind != OpKind::Expr) badMode("mov");
                emit8(0xA2);
                emit8(bit(s));
                return;
            case OpKind::Expr:
                switch (s.kind) {
                    case OpKind::C: emit8(0x92); emit8(bit(d)); return;
                    case OpKind::A: emit8(0xF5); emit8(direct(d)); return;
                    case OpKind::Imm: emit8(0x75); emit8(direct(d)); emit8(imm8(s)); return;
                    case OpKind::Rn: emit8(static_cast<uint8_t>(0x88 + s.reg)); emit8(direct(d)); return;
                    case OpKind::IndRi: emit8(static_cast<uint8_t>(0x86 + s.reg)); emit8(direct(d)); return;
                    case OpKind::Expr: {
                        uint8_t src = direct(s);
                        uint8_t dst = direct(d);
                        emit8(0x85);
                        emit8(src);
                        emit8(dst);
                        return;
                    }
                    default: badMode("mov");
                }
            case OpKind::Imm: bad("an immediate can't be a destination");
            default: badMode("mov");
        }
    }

    bool objectMode_;
    int stage_ = 1;
    std::vector<uint8_t> bytes_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::unordered_map<std::string, Sym> syms_;
    std::unordered_set<std::string> labelNames_;
    std::unordered_set<std::string> defined_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int64_t instrStart_ = 0;
    std::unordered_map<std::string, uint32_t> dataLabels_;
    uint32_t dataCursor_ = 0;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kMCS51CoffMachine;
    obj.textBytes.assign(a.bytes().begin(), a.bytes().end());
    obj.dataSize = a.dataSize();

    for (const auto &kv : a.codeLabels()) {
        obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
    }
    for (const auto &kv : a.dataLabels()) {
        obj.symbols.push_back({kv.first, kv.second, /*isDefined=*/true, /*isData=*/true});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_set<std::string> known;
    for (const auto &s : obj.symbols) known.insert(s.name);
    for (const auto &r : a.relocations()) {
        if (known.insert(r.symbolName).second) obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map; `symbols` is the codegen's own (label, isFunc) list.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                          const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    auto code = a.codeLabels();
    for (const auto &[name, isFunc] : sorted) {
        auto it = code.find(name);
        uint32_t addr = (it != code.end()) ? it->second : a.dataLabels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_"
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleMCS51(const std::string &asmText) {
    Assembler assembler(/*objectMode=*/false);
    assembler.run(parseProgram(asmText));
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleMCS51DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    Assembler assembler(allowExternal);
    assembler.run(parseProgram(asmText));
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleMCS51Object(const std::string &asmText) {
    Assembler assembler(/*objectMode=*/true);
    assembler.run(parseProgram(asmText));
    return buildObjectFile(assembler);
}

void patchMCS51Addr11(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    uint32_t addend = static_cast<uint32_t>((image[siteOffset] >> 5) << 8 | image[siteOffset + 1]);
    uint32_t target = value + addend;
    uint32_t next = siteFinalAddr + 2;
    if (target > 0xFFFF || (target & 0xF800) != (next & 0xF800)) {
        throw std::runtime_error("MCS51 link: ajmp/acall at " + hex4(siteFinalAddr) + " can't reach " + hex4(target) +
                                 " - it lies outside that instruction's 2K page; use ljmp/lcall");
    }
    image[siteOffset] = static_cast<uint8_t>((image[siteOffset] & 0x1F) | ((target >> 8) & 7) << 5);
    image[siteOffset + 1] = static_cast<uint8_t>(target & 0xFF);
}

}  // namespace rcc
