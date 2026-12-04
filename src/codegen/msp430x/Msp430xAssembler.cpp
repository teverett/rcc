#include "Msp430xAssembler.h"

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

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '$'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '$'; }

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
}

// `r0`-`r15`, and the real MSP430 register aliases `pc`(r0), `sp`(r1), `sr`/`cg1`(r2),
// `cg2`(r3); -1 otherwise.
int regNumber(const std::string &name) {
    std::string l = toLower(name);
    if (l == "pc") return 0;
    if (l == "sp") return 1;
    if (l == "sr" || l == "cg1") return 2;
    if (l == "cg2") return 3;
    if (l.size() == 2 && l[0] == 'r' && l[1] >= '0' && l[1] <= '9') return l[1] - '0';
    if (l.size() == 3 && l[0] == 'r' && l[1] == '1' && l[2] >= '0' && l[2] <= '5') return 10 + (l[2] - '0');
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
        // TI syntax also allows a trailing 'h' for hex ("0A4320h"); fold that in if the digits
        // we already scanned aren't valid decimal/octal but the whole run minus a trailing 'h' is.
        std::string digits = s_.substr(b, pos_ - b);
        if (base == 10 && !digits.empty() && (digits.back() == 'h' || digits.back() == 'H')) {
            base = 16;
            digits.pop_back();
        }
        std::string whole = s_.substr(start, pos_ - start);
        if (digits.empty()) fail("bad number '" + whole + "'");
        uint64_t v = 0;
        for (char c : digits) {
            int d = std::isdigit(static_cast<unsigned char>(c))   ? c - '0'
                    : std::isxdigit(static_cast<unsigned char>(c)) ? std::tolower(c) - 'a' + 10
                                                                    : 99;
            if (d >= base) fail(base == 8 ? "'" + whole + "' isn't a valid octal number" : "bad number '" + whole + "'");
            v = v * static_cast<uint64_t>(base) + static_cast<uint64_t>(d);
            if (v > 0xFFFFFFFFull) fail("number '" + whole + "' is too large");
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

// --- Operands -------------------------------------------------------------------------------

// TI assembler operand syntax: `Rn` (register), `@Rn` (indirect register), `@Rn+` (indirect
// autoincrement), `#expr` (immediate - always via PC autoincrement), `X(Rn)` (indexed),
// a bare symbol/expression (symbolic, PC-relative) and `&expr` (absolute).
struct Operand {
    enum Kind { Reg, Indirect, IndirectInc, Imm, Indexed, Symbolic, Absolute };
    Kind kind = Reg;
    int reg = 0;   // base register for Reg/Indirect/IndirectInc/Indexed; irrelevant otherwise
    NodeP expr;    // offset/value for Imm/Indexed/Symbolic/Absolute
    std::string text;

    // 2-bit source addressing-mode field.
    int asBits() const {
        switch (kind) {
            case Reg: return 0;
            case Indexed: case Symbolic: case Absolute: return 1;
            case Indirect: return 2;
            case IndirectInc: case Imm: return 3;
        }
        return 0;
    }
    // 1-bit destination addressing-mode field; Indirect/IndirectInc/Imm can't be a destination.
    int adBit() const { return kind == Reg ? 0 : 1; }
    // The register field value encoded alongside As/Ad (R0/PC for Imm and Symbolic, R2/SR for
    // Absolute - the register the CPU actually reads/writes through for that addressing mode).
    int regField() const {
        switch (kind) {
            case Reg: case Indirect: case IndirectInc: case Indexed: return reg;
            case Imm: case Symbolic: return 0;
            case Absolute: return 2;
        }
        return 0;
    }
    bool hasExtraWord() const { return kind == Imm || kind == Indexed || kind == Symbolic || kind == Absolute; }
    bool isRegisterMode() const { return kind == Reg; }
};

// `@Rn`/`@Rn+`: `reg` on success, else -1. `plus` reports whether a trailing `+` was consumed.
int parseIndirectReg(const std::string &body, bool &plus) {
    plus = !body.empty() && body.back() == '+';
    std::string r = plus ? trim(body.substr(0, body.size() - 1)) : body;
    return regNumber(r);
}

Operand parseOperand(const std::string &raw) {
    Operand op;
    op.text = trim(raw);
    std::string t = op.text;
    if (t.empty()) fail("missing operand");
    if (t[0] == '#') {
        op.kind = Operand::Imm;
        op.expr = parseExpr(t.substr(1));
        return op;
    }
    if (t[0] == '&') {
        op.kind = Operand::Absolute;
        op.expr = parseExpr(t.substr(1));
        return op;
    }
    if (t[0] == '@') {
        bool plus = false;
        int r = parseIndirectReg(trim(t.substr(1)), plus);
        if (r < 0) fail("'@' needs a register operand, not '" + t + "'");
        op.kind = plus ? Operand::IndirectInc : Operand::Indirect;
        op.reg = r;
        return op;
    }
    if (int r = regNumber(t); r >= 0) {
        op.kind = Operand::Reg;
        op.reg = r;
        return op;
    }
    if (t.back() == ')') {
        size_t open = t.rfind('(');
        if (open != std::string::npos && open > 0) {
            std::string inner = trim(t.substr(open + 1, t.size() - open - 2));
            int r = regNumber(inner);
            if (r >= 0) {
                op.kind = Operand::Indexed;
                op.reg = r;
                op.expr = parseExpr(t.substr(0, open));
                return op;
            }
        }
    }
    op.kind = Operand::Symbolic;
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
        if (c == '(') depth++;
        if (c == ')') depth--;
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

// `0` (word, no suffix), `1` (byte, `.B`), `2` (20-bit address word, `.A`); `20` for TSTA/
// CLRA/etc is represented structurally instead (always dispatched as a register-mode "address
// instruction", never through `widthSuffix`).
enum class Width { Word, Byte, Address };

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Dw, Db, Even, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    NodeP expr;
    std::vector<NodeP> data;
    std::string mnemonic;  // lowercase, suffix stripped
    bool hasSuffix = false;
    Width width = Width::Word;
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

// Splits a mnemonic token like "movx.a" into ("movx", Width::Address, true); a token with no
// '.' returns (token, Width::Word, false).
void splitSuffix(const std::string &word, std::string &base, Width &width, bool &hasSuffix) {
    size_t dot = word.find('.');
    if (dot == std::string::npos) {
        base = word;
        width = Width::Word;
        hasSuffix = false;
        return;
    }
    base = word.substr(0, dot);
    std::string suf = word.substr(dot + 1);
    hasSuffix = true;
    if (suf == "b" || suf == "B") {
        width = Width::Byte;
    } else if (suf == "w" || suf == "W") {
        width = Width::Word;
    } else if (suf == "a" || suf == "A") {
        width = Width::Address;
    } else {
        fail("'" + word + "' has an unknown size suffix (use .b, .w or .a)");
    }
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
            s = trim(rest.substr(1));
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
    if (!isIdentStart(word[0])) fail("'" + word + "' isn't an instruction");
    for (char c : word) {
        if (!isIdentChar(c)) fail("'" + word + "' isn't an instruction");
    }

    std::string lw = toLower(word);
    if (lw == "org") {
        line.kind = Line::Org;
        line.expr = parseExpr(rest);
        return line;
    }
    if (lw == "__line") {
        line.kind = Line::DebugLine;
        line.debugLine = std::atoi(rest.c_str());
        return line;
    }
    if (lw == "dw" || lw == ".word" || lw == "db" || lw == ".byte") {
        line.kind = (lw == "dw" || lw == ".word") ? Line::Dw : Line::Db;
        if (rest.empty()) fail("'" + word + "' needs at least one value");
        for (const auto &item : splitOperands(rest)) line.data.push_back(parseExpr(item));
        return line;
    }
    if (lw == "even" || lw == ".even") {
        if (!rest.empty()) fail("'" + word + "' takes no operand");
        line.kind = Line::Even;
        return line;
    }
    line.kind = Line::Instr;
    splitSuffix(lw, line.mnemonic, line.width, line.hasSuffix);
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

// Core double-operand opcode nibbles (shifted into bits 15:12), shared by the plain MSP430
// mnemonics and their MSP430X ".x" extended counterparts.
const std::unordered_map<std::string, uint16_t> &doubleOpNibble() {
    static const std::unordered_map<std::string, uint16_t> t = {
        {"mov", 0x4}, {"add", 0x5}, {"addc", 0x6}, {"subc", 0x7}, {"sub", 0x8}, {"cmp", 0x9},
        {"dadd", 0xA}, {"bit", 0xB}, {"bic", 0xC}, {"bis", 0xD}, {"xor", 0xE}, {"and", 0xF},
    };
    return t;
}

struct SingleOpInfo {
    uint16_t base;
    bool hasBW;
    // RRC/RRA/SWPB/SXT read-modify-write their one operand in place, so it can't be an
    // addressing mode that only reads (indirect, autoincrement, immediate); PUSH/CALL only
    // ever read theirs, so any source addressing mode - including `#imm`/`@Rn`/`@Rn+` - is
    // valid (`CALL #fn`/`PUSH #imm` are real, common MSP430 idioms).
    bool readOnly;
};
// Core single-operand (Format II) base words and whether that mnemonic has a `.B` byte form.
const std::unordered_map<std::string, SingleOpInfo> &singleOpTable() {
    static const std::unordered_map<std::string, SingleOpInfo> t = {
        {"rrc", {0x1000, true, false}}, {"swpb", {0x1080, false, false}}, {"rra", {0x1100, true, false}},
        {"sxt", {0x1180, false, false}}, {"push", {0x1200, true, true}}, {"call", {0x1280, false, true}},
    };
    return t;
}

// Format III (jump) 3-bit condition codes.
const std::unordered_map<std::string, uint16_t> &jumpCond() {
    static const std::unordered_map<std::string, uint16_t> t = {
        {"jnz", 0}, {"jne", 0}, {"jz", 1}, {"jeq", 1}, {"jnc", 2}, {"jlo", 2}, {"jc", 3}, {"jhs", 3},
        {"jn", 4}, {"jge", 5}, {"jl", 6}, {"jmp", 7},
    };
    return t;
}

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
        pendingRepeatValid_ = false;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                throw std::runtime_error("Msp430xAssembler: " + withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
        if (pendingRepeatValid_) fail("'rpt' must be immediately followed by a repeatable MSP430X instruction");
    }

    uint32_t here() const { return orgBase_ + offset_; }

    void define(const std::string &name, int64_t value, bool isLabel) {
        if (defined_.count(name)) fail("'" + name + "' is defined more than once");
        defined_[name] = true;
        symbols_[name] = {value, isLabel};
    }

    void processLine(const Line &line) {
        instrStart_ = here();
        for (const auto &lbl : line.labels) define(lbl, here(), true);
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                Value v = eval(line.expr);
                if (stage_ == 2 && !v.absolute() && !(v.local == 1 && v.extSign == 0)) {
                    fail("'" + line.equateName + "' must be a number or an address in this object");
                }
                define(line.equateName, v.v, v.local == 1);
                return;
            }
            case Line::Org: {
                Value v = eval(line.expr);
                if (!v.known && stage_ == 2) fail("'org' needs a value known when it's reached");
                if (v.v < 0 || v.v > 0xFFFF) fail("'org' address " + std::to_string(v.v) + " is outside 0-65535");
                if (offset_ != 0) fail("'org' must come before the first word");
                orgBase_ = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Dw:
                requireEven("a data word");
                for (const auto &e : line.data) emitAbsWord16(eval(e), "data word");
                return;
            case Line::Db:
                for (const auto &e : line.data) {
                    Value v = eval(e);
                    if (stage_ == 2 && !v.absolute()) fail("a 'db' byte can't hold an address");
                    if (v.known && v.absolute() && (v.v < -128 || v.v > 255)) fail("byte value " + std::to_string(v.v) + " is outside -128..255");
                    emit8(static_cast<uint8_t>(v.v));
                }
                return;
            case Line::Even:
                if (offset_ % 2) emit8(0);
                return;
            case Line::Instr:
                requireEven("an instruction");
                encodeInstr(line);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({here(), line.debugLine});
                return;
        }
    }

    void requireEven(const char *what) {
        if (here() % 2) fail(std::string(what) + " can't start at an odd address");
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
                    out.v = a.v + sign * b.v;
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
                    case '*': out.v = a.v * b.v; break;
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

    void emit16(uint16_t w) {
        bytes_.push_back(static_cast<uint8_t>(w & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((w >> 8) & 0xFF));
        offset_ += 2;
    }
    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }

    // A plain 16-bit word holding a value or an absolute address: immediate/absolute/indexed
    // extra words on a core (non-X) instruction, and `dw` words. In object mode a label gets
    // a ".." base-shift relocation and an undefined symbol one naming it.
    void emitAbsWord16(const Value &v, const std::string &what) {
        if (stage_ == 2) {
            if (allowExternal_) {
                bool relocatable = (v.local == 1 && v.extSign == 0) || (v.local == 0 && v.extSign == 1);
                if (!v.absolute() && !relocatable) fail("this " + what + " can't be relocated");
                if (v.local == 1) relocations_.push_back({offset_, "..", kMsp430xRelocAbs16});
                if (v.extSign == 1) relocations_.push_back({offset_, v.ext, kMsp430xRelocAbs16});
            }
            if (v.absolute() && (v.v < -32768 || v.v > 0xFFFF)) {
                fail(what + " " + std::to_string(v.v) + " doesn't fit in 16 bits");
            }
        }
        emit16(static_cast<uint16_t>(v.v));
    }

    // A symbolic-mode (PC-relative) extra word: the displacement from the address after the
    // word. In object mode a reference to a named label or an undefined symbol is relocated
    // (the word holds the constant addend).
    void emitRelWord16(const Value &target) {
        uint32_t next = here() + 2;
        if (stage_ == 2 && allowExternal_) {
            if (target.extSign == 1 && target.local == 0) {
                relocations_.push_back({offset_, target.ext, kMsp430xRelocRel16});
                emit16(static_cast<uint16_t>(target.v));
                return;
            }
            if (target.local == 1 && target.extSign == 0 && !target.localSym.empty()) {
                relocations_.push_back({offset_, target.localSym, kMsp430xRelocRel16});
                emit16(static_cast<uint16_t>(target.v - target.localBase));
                return;
            }
            if (target.extSign != 0 || (target.local != 1 && target.local != 0)) fail("this address can't be relocated");
            if (target.local == 0) fail("a symbolic-mode operand needs an address in this program, not a number (use '#' or '&')");
        }
        if (stage_ == 2 && target.absolute() && (target.v < 0 || target.v > 0xFFFF)) {
            fail("address " + std::to_string(target.v) + " is outside 0-65535");
        }
        emit16(static_cast<uint16_t>(target.v - static_cast<int64_t>(next)));
    }

    // Splits a (not-necessarily-relocatable) value into its low 16 bits and bits 19:16, for an
    // MSP430X 20-bit immediate/absolute/indexed extra word plus the owning extension word's
    // high-nibble field.
    static void split20(int64_t v, uint16_t &low16, uint8_t &high4) {
        uint32_t uv = static_cast<uint32_t>(v) & 0xFFFFF;
        low16 = static_cast<uint16_t>(uv & 0xFFFF);
        high4 = static_cast<uint8_t>((uv >> 16) & 0xF);
    }

    // Emits a core (16-bit) operand's extra word, if it has one, and returns nothing further -
    // the opcode word itself was already emitted by the caller.
    void emitCoreExtra(const Operand &op) {
        switch (op.kind) {
            case Operand::Imm: emitAbsWord16(eval(op.expr), "immediate"); return;
            case Operand::Absolute: emitAbsWord16(eval(op.expr), "absolute address"); return;
            case Operand::Indexed: emitAbsWord16(eval(op.expr), "index"); return;
            case Operand::Symbolic: emitRelWord16(eval(op.expr)); return;
            default: return;
        }
    }

    // Emits an X-extended (20-bit-capable) operand's extra word (the low 16 bits; the caller
    // has already folded the high nibble into the extension word) if it has one. A symbolic
    // operand's displacement stays a 16-bit PC-relative value (bits19:16 of its own extension-
    // word field are always 0): the base register (PC) already supplies the full 20-bit
    // address, so only a 16-bit signed offset from it is ever needed.
    void emitExtendedExtra(const Operand &op) {
        switch (op.kind) {
            case Operand::Imm: case Operand::Absolute: case Operand::Indexed: {
                Value v = eval(op.expr);
                uint16_t low16;
                uint8_t high4;
                split20(v.v, low16, high4);
                emitAbsWord16(Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, "operand");
                return;
            }
            case Operand::Symbolic: emitRelWord16(eval(op.expr)); return;
            default: return;
        }
    }

    // bits19:16 this X-extended operand contributes to its extension word (0 for anything
    // without an extra word, and for a symbolic operand - see emitExtendedExtra()).
    uint8_t extendedHighNibble(const Operand &op) {
        if (op.kind != Operand::Imm && op.kind != Operand::Absolute && op.kind != Operand::Indexed) return 0;
        Value v = eval(op.expr);
        uint16_t low16;
        uint8_t high4;
        split20(v.v, low16, high4);
        (void)low16;
        return high4;
    }

    static uint16_t widthBits(Width w, uint8_t &al, uint8_t &bw) {
        switch (w) {
            case Width::Byte: al = 1; bw = 1; return 1;
            case Width::Word: al = 1; bw = 0; return 0;
            case Width::Address: al = 0; bw = 1; return 0;
        }
        al = 1;
        bw = 0;
        return 0;
    }

    void requireCount(const std::vector<Operand> &ops, size_t n, const std::string &m) {
        if (ops.size() == n) return;
        if (n == 0) fail("'" + m + "' takes no operand");
        fail("'" + m + "' takes " + std::to_string(n) + (n == 1 ? " operand" : " operands") + ", not " +
             std::to_string(ops.size()));
    }
    static void requireDestOk(const Operand &op, const std::string &m) {
        if (op.kind == Operand::Indirect || op.kind == Operand::IndirectInc || op.kind == Operand::Imm) {
            fail("'" + m + "' can't write through '" + op.text + "' (destination can't be indirect or immediate)");
        }
    }
    static void noByteSuffix(bool hasSuffix, Width w, const std::string &m) {
        if (hasSuffix && w == Width::Byte) fail("'" + m + "' has no byte (.B) form");
    }
    static void noSuffixAtAll(bool hasSuffix, const std::string &m) {
        if (hasSuffix) fail("'" + m + "' takes no size suffix");
    }

    // --- Core Format I/II/III -------------------------------------------------------------

    void emitDoubleOp(uint16_t opNibble, const Operand &src, const Operand &dst, Width w) {
        requireDestOk(dst, "(double-operand)");
        uint8_t bw = (w == Width::Byte) ? 1 : 0;
        uint16_t word = static_cast<uint16_t>((opNibble << 12) | (src.regField() << 8) | (dst.adBit() << 7) |
                                               (bw << 6) | (src.asBits() << 4) | dst.regField());
        emit16(word);
        emitCoreExtra(src);
        emitCoreExtra(dst);
    }

    void emitSingleOp(uint16_t base, bool hasBW, bool readOnly, const Operand &dst, Width w) {
        if (!readOnly) requireDestOk(dst, "(single-operand)");
        uint8_t bw = (w == Width::Byte) ? 1 : 0;
        if (bw && !hasBW) fail("this instruction has no byte (.B) form");
        uint16_t word = static_cast<uint16_t>(base | (bw << 6) | (dst.asBits() << 4) | dst.regField());
        emit16(word);
        emitCoreExtra(dst);
    }

    // `src op dst` where `src` is a constant generated via R2/R3 (`cgReg`, `cgAs`) - every
    // emulated single-operand instruction (CLR/DEC/INC/.../TST) is really this.
    void emitEmulatedViaCg(uint16_t opNibble, int cgReg, int cgAs, const Operand &dst, Width w) {
        Operand src;
        src.kind = Operand::Reg;
        src.reg = cgReg;
        (void)cgAs;
        // `cgAs` is folded directly into the encoded word below rather than through
        // asBits(), since a plain Reg operand always reports As=0 - this is the one place a
        // register operand's own `As` field needs to be something other than 0.
        requireDestOk(dst, "(emulated)");
        uint8_t bw = (w == Width::Byte) ? 1 : 0;
        uint16_t word = static_cast<uint16_t>((opNibble << 12) | (cgReg << 8) | (dst.adBit() << 7) | (bw << 6) |
                                               (cgAs << 4) | dst.regField());
        emit16(word);
        emitCoreExtra(dst);
    }

    // `op dst,dst` (RLA/RLC and their X forms): the destination operand's own extra word (if
    // any) is emitted twice, once for the source half and once for the destination half, since
    // Format I always encodes two independent operand slots even when they're the same text.
    void emitSelfDup(uint16_t opNibble, const Operand &dst, Width w, bool extended, const std::string &m) {
        requireDestOk(dst, "(emulated)");
        uint8_t bw;
        if (extended) {
            uint8_t al;
            widthBits(w, al, bw);
            bool registerMode = dst.kind == Operand::Reg;
            uint8_t rptSel = 0, repField = 0;
            takeRepeat(rptSel, repField, registerMode);
            uint8_t high = registerMode ? 0 : extendedHighNibble(dst);
            emitExtensionWord(/*zc=*/0, rptSel, al, /*srcHigh=*/high, /*dstHigh=*/high, repField, registerMode);
        } else {
            if (w == Width::Address) fail("'" + m + "' has no .A form (use its 'x' extended form instead)");
            bw = (w == Width::Byte) ? 1 : 0;
        }
        uint16_t word = static_cast<uint16_t>((opNibble << 12) | (dst.regField() << 8) | (dst.adBit() << 7) |
                                               (bw << 6) | (dst.asBits() << 4) | dst.regField());
        emit16(word);
        if (extended) {
            emitExtendedExtra(dst);
            emitExtendedExtra(dst);
        } else {
            emitCoreExtra(dst);
            emitCoreExtra(dst);
        }
    }

    int64_t branchOffset(const Operand &op, const std::string &m) {
        if (op.kind != Operand::Symbolic) fail("'" + m + "' needs a label as its target, not '" + op.text + "'");
        Value v = eval(op.expr);
        if (stage_ == 1) return 0;
        if (allowExternal_ && !(v.local == 1 && v.extSign == 0)) fail("'" + m + "' target must be a label in this object");
        int64_t delta = v.v - static_cast<int64_t>(here() + 2);
        if (delta % 2) fail("'" + m + "' target is at an odd address");
        return delta / 2;
    }

    void emitJump(uint16_t cond, const Operand &target, const std::string &m) {
        int64_t off = branchOffset(target, m);
        if (off < -512 || off > 511) fail("'" + m + "' target is out of range (" + std::to_string(off) + " words; -512..511)");
        emit16(static_cast<uint16_t>(0x2000 | (cond << 10) | (static_cast<uint16_t>(off) & 0x3FF)));
    }

    // --- MSP430X extension words -----------------------------------------------------------

    // `registerMode`: both operands (or the sole operand) are plain register-direct, so the
    // extension word carries ZC/repeat instead of address high nibbles (see Msp430xAssembler.h's
    // class comment and docs/platforms.md's own msp430x section for the field layout this
    // mirrors exactly from the MSP430x5xx/6xx Family User's Guide, Table 4-11/4-12).
    void emitExtensionWord(uint8_t zc, uint8_t rptSel, uint8_t al, uint8_t srcHigh, uint8_t dstHigh, uint8_t repField,
                            bool registerMode) {
        uint16_t word = 0x1800;
        word |= static_cast<uint16_t>(al) << 6;
        if (registerMode) {
            word |= static_cast<uint16_t>(zc) << 8;
            word |= static_cast<uint16_t>(rptSel) << 7;
            word |= static_cast<uint16_t>(repField & 0xF);
        } else {
            word |= static_cast<uint16_t>(srcHigh & 0xF) << 7;
            word |= static_cast<uint16_t>(dstHigh & 0xF);
        }
        emit16(word);
    }

    // Consumes (and clears) a pending `rpt` set by the line just before this one, if any;
    // fails if the instruction about to be encoded can't carry a repeat field (only a
    // register-mode MSP430X extension word has one).
    bool takeRepeat(uint8_t &rptSel, uint8_t &repField, bool registerMode) {
        if (!pendingRepeatValid_) {
            rptSel = 0;
            repField = 0;
            return false;
        }
        if (!registerMode) fail("'rpt' only applies to an MSP430X instruction whose operands are all register-direct");
        rptSel = pendingRepeatSel_;
        repField = pendingRepeatField_;
        pendingRepeatValid_ = false;
        return true;
    }

    void emitExtendedDoubleOp(uint16_t opNibble, const Operand &src, const Operand &dst, Width w) {
        requireDestOk(dst, "(double-operand)");
        uint8_t al, bw;
        widthBits(w, al, bw);
        bool registerMode = src.isRegisterMode() && dst.kind == Operand::Reg;
        uint8_t rptSel = 0, repField = 0;
        takeRepeat(rptSel, repField, registerMode);
        uint8_t srcHigh = registerMode ? 0 : extendedHighNibble(src);
        uint8_t dstHigh = registerMode ? 0 : extendedHighNibble(dst);
        emitExtensionWord(/*zc=*/0, rptSel, al, srcHigh, dstHigh, repField, registerMode);
        uint16_t word = static_cast<uint16_t>((opNibble << 12) | (src.regField() << 8) | (dst.adBit() << 7) |
                                               (bw << 6) | (src.asBits() << 4) | dst.regField());
        emit16(word);
        emitExtendedExtra(src);
        emitExtendedExtra(dst);
    }

    // `zcForced`: -1 leaves ZC at 0 (the real carry bit is used, e.g. RRCX); 1 forces ZC=1
    // (RRUX - "synthesized as RRC but with the Z/C bit set", per the real MSP430X ISA).
    void emitExtendedSingleOp(uint16_t base, bool hasBW, bool readOnly, const Operand &dst, Width w, int zcForced = 0) {
        if (!readOnly) requireDestOk(dst, "(single-operand)");
        uint8_t al, bw;
        widthBits(w, al, bw);
        bool registerMode = dst.kind == Operand::Reg;
        uint8_t rptSel = 0, repField = 0;
        takeRepeat(rptSel, repField, registerMode);
        uint8_t dstHigh = registerMode ? 0 : extendedHighNibble(dst);
        emitExtensionWord(static_cast<uint8_t>(zcForced > 0 ? 1 : 0), rptSel, al, /*srcHigh=*/0, dstHigh, repField,
                           registerMode);
        // `bw` doubles as the opcode word's own ".A" marker (AL=0,BW=1 - see widthBits()), so
        // only a real `.B` request, not every `bw`-set case, needs a byte-form check.
        if (w == Width::Byte && !hasBW) fail("this instruction has no byte (.B) form");
        uint16_t word = static_cast<uint16_t>(base | (bw << 6) | (dst.asBits() << 4) | dst.regField());
        emit16(word);
        emitExtendedExtra(dst);
    }

    void emitExtendedEmulatedViaCg(uint16_t opNibble, int cgReg, int cgAs, const Operand &dst, Width w) {
        requireDestOk(dst, "(emulated)");
        uint8_t al, bw;
        widthBits(w, al, bw);
        bool registerMode = dst.kind == Operand::Reg;  // the CG source is always register-mode
        uint8_t dstHigh = registerMode ? 0 : extendedHighNibble(dst);
        emitExtensionWord(0, 0, al, /*srcHigh=*/0, dstHigh, 0, registerMode);
        uint16_t word = static_cast<uint16_t>((opNibble << 12) | (cgReg << 8) | (dst.adBit() << 7) | (bw << 6) |
                                               (cgAs << 4) | dst.regField());
        emit16(word);
        emitExtendedExtra(dst);
    }

    // --- MSP430X address instructions (MOVA/CMPA/ADDA/SUBA/BRA/CALLA/RETA/PUSHM/POPM/RRCM
    //     family) - a single 16-bit word (plus, for some addressing modes, one more plain
    //     16-bit word), no extension word. See Msp430xAssembler.cpp's own header comment and
    //     docs/platforms.md for where these exact mode-field values come from (GNU binutils'
    //     opcodes/msp430-decode.opc, cross-checked against the MSP430x5xx/6xx Family User's
    //     Guide's instruction-level reference).
    void emitMova(const Operand &src, const Operand &dstReg, const std::string &m) {
        int dstr = requireRegOperand(dstReg, m);
        switch (src.kind) {
            case Operand::Indirect: emitAddrWord(0x0000, src.reg, 0, dstr); return;
            case Operand::IndirectInc: emitAddrWord(0x0000, src.reg, 1, dstr); return;
            case Operand::Absolute: {
                Value v = eval(src.expr);
                uint16_t low;
                uint8_t high;
                split20(v.v, low, high);
                emitAddrWordWithExtra(0x0000, high, 2, dstr, Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, false);
                return;
            }
            case Operand::Indexed: {
                emitAddrWord(0x0000, src.reg, 3, dstr);
                emitAbsWord16(eval(src.expr), "index");
                return;
            }
            case Operand::Symbolic: {
                emitAddrWord(0x0000, src.reg, 3, dstr);
                emitRelWord16(eval(src.expr));
                return;
            }
            case Operand::Imm: {
                Value v = eval(src.expr);
                uint16_t low;
                uint8_t high;
                split20(v.v, low, high);
                emitAddrWordWithExtra(0x0000, high, 8, dstr, Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, false);
                return;
            }
            case Operand::Reg: emitAddrWord(0x0000, src.reg, 0xC, dstr); return;
        }
    }

    // `MOVA Rsrc,&abs20` / `MOVA Rsrc,z16(Rdst)` - the only two MOVA forms whose destination
    // isn't a plain register.
    void emitMovaToMem(const Operand &srcReg, const Operand &dst) {
        int srcr = requireRegOperand(srcReg, "mova");
        if (dst.kind == Operand::Absolute) {
            Value v = eval(dst.expr);
            uint16_t low;
            uint8_t high;
            split20(v.v, low, high);
            emitAddrWord(0x0000, srcr, 6, high);
            emitAbsWord16(Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, "absolute address");
            return;
        }
        if (dst.kind == Operand::Indexed) {
            emitAddrWord(0x0000, srcr, 7, dst.reg);
            emitAbsWord16(eval(dst.expr), "index");
            return;
        }
        fail("'mova' can't write through '" + dst.text + "'");
    }

    static int requireRegOperand(const Operand &op, const std::string &m) {
        if (op.kind != Operand::Reg) fail("'" + m + "' needs a plain register here, not '" + op.text + "'");
        return op.reg;
    }

    void emitAddrWord(uint16_t base, int top4, int mode4, int bottom4) {
        emit16(static_cast<uint16_t>(base | ((top4 & 0xF) << 8) | ((mode4 & 0xF) << 4) | (bottom4 & 0xF)));
    }
    void emitAddrWordWithExtra(uint16_t base, int top4, int mode4, int bottom4, const Value &extra, bool pcRelative) {
        emitAddrWord(base, top4, mode4, bottom4);
        if (pcRelative) {
            emitRelWord16(extra);
        } else {
            emitAbsWord16(extra, "operand");
        }
    }

    void emitCmpAddSubA(uint16_t modeReg, uint16_t modeImm, const Operand &src, const Operand &dst,
                        const std::string &m) {
        int dstr = requireRegOperand(dst, m);
        if (src.kind == Operand::Reg) {
            emitAddrWord(0x0000, src.reg, modeReg, dstr);
            return;
        }
        if (src.kind == Operand::Imm) {
            Value v = eval(src.expr);
            uint16_t low;
            uint8_t high;
            split20(v.v, low, high);
            emitAddrWordWithExtra(0x0000, high, modeImm, dstr,
                                   Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, false);
            return;
        }
        fail("'" + m + "' source must be a register or '#imm20', not '" + src.text + "'");
    }

    void emitCalla(const Operand &dst) {
        switch (dst.kind) {
            case Operand::Reg: emitAddrWord(0x1300, 0, 4 | dst.asBits(), dst.reg); return;
            case Operand::Indirect: emitAddrWord(0x1300, 0, 4 | dst.asBits(), dst.reg); return;
            case Operand::IndirectInc: emitAddrWord(0x1300, 0, 4 | dst.asBits(), dst.reg); return;
            case Operand::Indexed: {
                emitAddrWord(0x1300, 0, 4 | dst.asBits(), dst.reg);
                emitAbsWord16(eval(dst.expr), "index");
                return;
            }
            case Operand::Absolute: {
                Value v = eval(dst.expr);
                uint16_t low;
                uint8_t high;
                split20(v.v, low, high);
                emitAddrWordWithExtra(0x1300, 0, 0x8, high,
                                       Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, false);
                return;
            }
            case Operand::Symbolic: {
                // A 20-bit signed PC-relative call: the extra word holds a 20-bit addend
                // (bits19:16 in the opcode word's own low nibble), so a cross-object target
                // needs a 20-bit-capable relocation this assembler doesn't implement (see
                // docs/known-bugs.md); only resolved-in-object (local) targets are supported.
                Value v = eval(dst.expr);
                if (!v.known) {
                    emitAddrWord(0x1300, 0, 0x9, 0);
                    emit16(0);
                    return;
                }
                if (stage_ == 2 && !v.absolute() && (allowExternal_ && !(v.local == 1 && v.extSign == 0))) {
                    fail("'calla' needs a label resolvable in this object, not an external symbol");
                }
                int64_t disp = v.v - static_cast<int64_t>(here() + 4);
                uint16_t low;
                uint8_t high;
                split20(disp, low, high);
                emitAddrWord(0x1300, 0, 0x9, high);
                emit16(low);
                return;
            }
            case Operand::Imm: {
                Value v = eval(dst.expr);
                uint16_t low;
                uint8_t high;
                split20(v.v, low, high);
                emitAddrWordWithExtra(0x1300, 0, 0xB, high,
                                       Value{v.v & 0xFFFF, v.local, v.localSym, v.localBase, v.ext, v.extSign, v.known}, false);
                return;
            }
        }
    }

    // RRCM/RRAM/RLAM/RRUM: `#n,Rdst` or `Rn,Rdst` (the repeat count can itself be a register).
    void emitRotateM(uint16_t subop, const std::vector<Operand> &ops, Width w, const std::string &m) {
        requireCount(ops, 2, m);
        int dstr = requireRegOperand(ops[1], m);
        uint8_t wbit = (w == Width::Address) ? 0 : 1;
        if (ops[0].kind == Operand::Imm) {
            Value v = eval(ops[0].expr);
            if (!v.absolute() || v.v < 1 || v.v > 4) fail("'" + m + "' count must be a number from 1 to 4");
            emit16(static_cast<uint16_t>(((v.v - 1) << 10) | (subop << 8) | 0x0040 | (wbit << 4) | dstr));
            return;
        }
        fail("'" + m + "' needs '#1'..'#4' as its repeat count, not '" + ops[0].text + "'");
    }

    // PUSHM/POPM: `#n,Rsrc`/`#n,Rdst` (`n` registers starting at Rsrc/Rdst, going downward).
    void emitPushPopM(uint16_t base, const std::vector<Operand> &ops, Width w, const std::string &m) {
        requireCount(ops, 2, m);
        int reg = requireRegOperand(ops[1], m);
        if (ops[0].kind != Operand::Imm) fail("'" + m + "' needs '#n' as its register count, not '" + ops[0].text + "'");
        Value v = eval(ops[0].expr);
        if (!v.absolute() || v.v < 1 || v.v > 16) fail("'" + m + "' register count must be 1..16");
        uint8_t wbit = (w == Width::Address) ? 0 : 1;
        emit16(static_cast<uint16_t>(base | (wbit << 8) | ((v.v - 1) << 4) | reg));
    }

    void encodeInstr(const Line &line);

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, Symbol> symbols_;
    std::unordered_map<std::string, bool> defined_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t instrStart_ = 0;
    int stage_ = 1;
    bool allowExternal_;
    bool pendingRepeatValid_ = false;
    uint8_t pendingRepeatSel_ = 0;
    uint8_t pendingRepeatField_ = 0;

   public:
    void setPendingRepeat(uint8_t sel, uint8_t field) {
        pendingRepeatValid_ = true;
        pendingRepeatSel_ = sel;
        pendingRepeatField_ = field;
    }
};

// Real MSP430 instructions that aren't implemented at all (none, currently - every documented
// mnemonic in the MSP430/MSP430X ISA is encoded above); kept as the hook for a clear error
// message if that ever changes.
const std::unordered_set<std::string> &reservedUnimplemented() {
    static const std::unordered_set<std::string> s = {};
    return s;
}

void Assembler::encodeInstr(const Line &line) {
    const std::string &m = line.mnemonic;
    const auto &ops = line.operands;
    Width w = line.width;

    if (m == "rpt") {
        requireCount(ops, 1, m);
        if (ops[0].kind == Operand::Imm) {
            Value v = eval(ops[0].expr);
            if (!v.absolute() || v.v < 1 || v.v > 16) fail("'rpt' count must be a number from 1 to 16");
            setPendingRepeat(0, static_cast<uint8_t>(v.v - 1));
            return;
        }
        if (ops[0].kind == Operand::Reg) {
            setPendingRepeat(1, static_cast<uint8_t>(ops[0].reg));
            return;
        }
        fail("'rpt' needs '#n' or a register, not '" + ops[0].text + "'");
    }

    // --- Core Format I (double-operand) ---------------------------------------------------
    if (auto it = doubleOpNibble().find(m); it != doubleOpNibble().end()) {
        noSuffixAtAll(false, m);
        requireCount(ops, 2, m);
        emitDoubleOp(it->second, ops[0], ops[1], w);
        return;
    }

    // --- Core Format II (single-operand) --------------------------------------------------
    if (auto it = singleOpTable().find(m); it != singleOpTable().end()) {
        requireCount(ops, 1, m);
        emitSingleOp(it->second.base, it->second.hasBW, it->second.readOnly, ops[0], w);
        return;
    }
    if (m == "reti") {
        requireCount(ops, 0, m);
        noSuffixAtAll(line.hasSuffix, m);
        emit16(0x1300);
        return;
    }

    // --- Core Format III (jump) ------------------------------------------------------------
    if (auto it = jumpCond().find(m); it != jumpCond().end()) {
        requireCount(ops, 1, m);
        noSuffixAtAll(line.hasSuffix, m);
        emitJump(it->second, ops[0], m);
        return;
    }

    // --- Core emulated instructions (constant generator / self-reference tricks) ----------
    if (m == "clr") { requireCount(ops, 1, m); emitEmulatedViaCg(0x4, 3, 0, ops[0], w); return; }
    if (m == "tst") { requireCount(ops, 1, m); emitEmulatedViaCg(0x9, 3, 0, ops[0], w); return; }
    if (m == "dec") { requireCount(ops, 1, m); emitEmulatedViaCg(0x8, 3, 1, ops[0], w); return; }
    if (m == "decd") { requireCount(ops, 1, m); emitEmulatedViaCg(0x8, 3, 2, ops[0], w); return; }
    if (m == "inc") { requireCount(ops, 1, m); emitEmulatedViaCg(0x5, 3, 1, ops[0], w); return; }
    if (m == "incd") { requireCount(ops, 1, m); emitEmulatedViaCg(0x5, 3, 2, ops[0], w); return; }
    if (m == "inv") { requireCount(ops, 1, m); emitEmulatedViaCg(0xE, 3, 3, ops[0], w); return; }
    if (m == "adc") { requireCount(ops, 1, m); emitEmulatedViaCg(0x6, 3, 0, ops[0], w); return; }
    if (m == "dadc") { requireCount(ops, 1, m); emitEmulatedViaCg(0xA, 3, 0, ops[0], w); return; }
    if (m == "sbc") { requireCount(ops, 1, m); emitEmulatedViaCg(0x7, 3, 0, ops[0], w); return; }
    if (m == "rla") { requireCount(ops, 1, m); emitSelfDup(0x5, ops[0], w, false, m); return; }
    if (m == "rlc") { requireCount(ops, 1, m); emitSelfDup(0x6, ops[0], w, false, m); return; }
    if (m == "pop") { requireCount(ops, 1, m); emitEmulatedViaCg(0x4, 1, 3, ops[0], w); return; }
    if (m == "ret") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0x4130); return; }
    if (m == "br") {
        requireCount(ops, 1, m);
        noSuffixAtAll(line.hasSuffix, m);
        Operand pcDst;
        pcDst.kind = Operand::Reg;
        pcDst.reg = 0;
        emitDoubleOp(0x4, ops[0], pcDst, Width::Word);
        return;
    }
    if (m == "nop") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0x4303); return; }
    if (m == "clrc") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xC312); return; }
    if (m == "clrn") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xC222); return; }
    if (m == "clrz") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xC322); return; }
    if (m == "setc") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xD312); return; }
    if (m == "setn") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xD222); return; }
    if (m == "setz") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xD322); return; }
    if (m == "dint") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xC232); return; }
    if (m == "eint") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0xD232); return; }

    // --- MSP430X extended double-operand ("x" forms) --------------------------------------
    static const std::unordered_map<std::string, uint16_t> kXDouble = {
        {"movx", 0x4}, {"addx", 0x5}, {"addcx", 0x6}, {"subx", 0x7}, {"subcx", 0x8}, {"cmpx", 0x9},
        {"daddx", 0xA}, {"bitx", 0xB}, {"bicx", 0xC}, {"bisx", 0xD}, {"xorx", 0xE}, {"andx", 0xF},
    };
    if (auto it = kXDouble.find(m); it != kXDouble.end()) {
        requireCount(ops, 2, m);
        emitExtendedDoubleOp(it->second, ops[0], ops[1], w);
        return;
    }

    // --- MSP430X extended single-operand ("x" forms) --------------------------------------
    if (m == "rrcx") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1000, true, false, ops[0], w, -1); return; }
    if (m == "rrux") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1000, true, false, ops[0], w, 1); return; }
    if (m == "rrax") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1100, true, false, ops[0], w, -1); return; }
    if (m == "swpbx") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1080, false, false, ops[0], w, -1); return; }
    if (m == "sxtx") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1180, false, false, ops[0], w, -1); return; }
    if (m == "pushx") { requireCount(ops, 1, m); emitExtendedSingleOp(0x1200, true, true, ops[0], w, -1); return; }

    // --- MSP430X extended emulated instructions --------------------------------------------
    if (m == "clrx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x4, 3, 0, ops[0], w); return; }
    if (m == "tstx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x9, 3, 0, ops[0], w); return; }
    if (m == "decx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x8, 3, 1, ops[0], w); return; }
    if (m == "decdx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x8, 3, 2, ops[0], w); return; }
    if (m == "incx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x5, 3, 1, ops[0], w); return; }
    if (m == "incdx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x5, 3, 2, ops[0], w); return; }
    if (m == "invx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0xE, 3, 3, ops[0], w); return; }
    if (m == "adcx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x6, 3, 0, ops[0], w); return; }
    if (m == "dadcx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0xA, 3, 0, ops[0], w); return; }
    if (m == "sbcx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x7, 3, 0, ops[0], w); return; }
    if (m == "popx") { requireCount(ops, 1, m); emitExtendedEmulatedViaCg(0x4, 1, 3, ops[0], w); return; }
    if (m == "rlax") {
        requireCount(ops, 1, m);
        emitSelfDup(0x5, ops[0], w, true, m);
        return;
    }
    if (m == "rlcx") {
        requireCount(ops, 1, m);
        emitSelfDup(0x6, ops[0], w, true, m);
        return;
    }

    // --- MSP430X address instructions -------------------------------------------------------
    if (m == "mova") {
        requireCount(ops, 2, m);
        noSuffixAtAll(line.hasSuffix, m);
        if (ops[1].kind == Operand::Reg) {
            emitMova(ops[0], ops[1], m);
        } else {
            emitMovaToMem(ops[0], ops[1]);
        }
        return;
    }
    if (m == "cmpa") { requireCount(ops, 2, m); noSuffixAtAll(line.hasSuffix, m); emitCmpAddSubA(0xD, 0x9, ops[0], ops[1], m); return; }
    if (m == "adda") { requireCount(ops, 2, m); noSuffixAtAll(line.hasSuffix, m); emitCmpAddSubA(0xE, 0xA, ops[0], ops[1], m); return; }
    if (m == "suba") { requireCount(ops, 2, m); noSuffixAtAll(line.hasSuffix, m); emitCmpAddSubA(0xF, 0xB, ops[0], ops[1], m); return; }
    if (m == "bra") {
        requireCount(ops, 1, m);
        noSuffixAtAll(line.hasSuffix, m);
        Operand pcDst;
        pcDst.kind = Operand::Reg;
        pcDst.reg = 0;
        emitMova(ops[0], pcDst, m);
        return;
    }
    if (m == "reta") { requireCount(ops, 0, m); noSuffixAtAll(line.hasSuffix, m); emit16(0x0110); return; }
    if (m == "calla") { requireCount(ops, 1, m); noSuffixAtAll(line.hasSuffix, m); emitCalla(ops[0]); return; }
    if (m == "clra") { requireCount(ops, 1, m); noSuffixAtAll(line.hasSuffix, m); int r = requireRegOperand(ops[0], m); emit16(static_cast<uint16_t>(0x4300 | (3 << 8) | r)); return; }
    if (m == "tsta") {
        requireCount(ops, 1, m);
        noSuffixAtAll(line.hasSuffix, m);
        Operand zero;
        zero.kind = Operand::Imm;
        zero.expr = std::make_shared<Node>();
        zero.text = "#0";
        emitCmpAddSubA(0, 0x9, zero, ops[0], m);
        return;
    }
    if (m == "incda") { requireCount(ops, 1, m); noSuffixAtAll(line.hasSuffix, m); Operand two; two.kind = Operand::Imm; auto n = std::make_shared<Node>(); n->num = 2; two.expr = n; two.text = "#2"; emitCmpAddSubA(0, 0xA, two, ops[0], m); return; }
    if (m == "decda") { requireCount(ops, 1, m); noSuffixAtAll(line.hasSuffix, m); Operand two; two.kind = Operand::Imm; auto n = std::make_shared<Node>(); n->num = 2; two.expr = n; two.text = "#2"; emitCmpAddSubA(0, 0xB, two, ops[0], m); return; }
    if (m == "rrcm") { emitRotateM(0, ops, w, m); return; }
    if (m == "rram") { emitRotateM(1, ops, w, m); return; }
    if (m == "rlam") { emitRotateM(2, ops, w, m); return; }
    if (m == "rrum") { emitRotateM(3, ops, w, m); return; }
    if (m == "pushm") { emitPushPopM(0x1400, ops, w, m); return; }
    if (m == "popm") { emitPushPopM(0x1600, ops, w, m); return; }

    if (reservedUnimplemented().count(m)) fail("'" + m + "' is reserved/undefined on the MSP430X");
    fail("unknown instruction '" + m + "'");
}

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kMsp430xCoffMachine;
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
        throw std::runtime_error("Msp430xAssembler: " + e.msg);
    }
}

}  // namespace

std::string assembleMsp430x(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleMsp430xDebugMap(const std::string &asmText, const std::string &sourcePath,
                                     const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleMsp430xObject(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
