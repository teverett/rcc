#include "Pdp11Assembler.h"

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

// `r0`-`r7`, `sp` (r6), `pc` (r7); -1 otherwise.
int regNumber(const std::string &name) {
    std::string l = toLower(name);
    if (l == "sp") return 6;
    if (l == "pc") return 7;
    if (l.size() == 2 && l[0] == 'r' && l[1] >= '0' && l[1] <= '7') return l[1] - '0';
    return -1;
}

// FP11 accumulators `ac0`-`ac5` or `f0`-`f5`; -1 otherwise (`ac6`/`ac7` don't exist).
int fpAccNumber(const std::string &name) {
    std::string l = toLower(name);
    if (l.size() == 3 && l[0] == 'a' && l[1] == 'c' && l[2] >= '0' && l[2] <= '5') return l[2] - '0';
    if (l.size() == 2 && l[0] == 'f' && l[1] >= '0' && l[1] <= '5') return l[1] - '0';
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
    bool peekIs(char c, char notNext = 0) {
        skipWs();
        return pos_ < s_.size() && s_[pos_] == c && (notNext == 0 || pos_ + 1 >= s_.size() || s_[pos_ + 1] != notNext);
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
            if (regNumber(name) >= 0 || fpAccNumber(name) >= 0) {
                fail("register '" + name + "' can't be used in an expression");
            }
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

// The eight PDP-11 addressing modes, plus the PC forms MACRO-11 spells separately (`#n` is
// mode 2 on PC, `@#n` mode 3, `addr` mode 6, `@addr` mode 7) and an FP11 accumulator (mode 0
// of an FSRC/FDST operand).
struct Operand {
    enum Kind { Reg, Deferred, AutoInc, AutoIncDef, AutoDec, AutoDecDef, Index, IndexDef, Imm, Abs, Rel, RelDef, FpAcc };
    Kind kind = Reg;
    int reg = 0;
    NodeP expr;
    std::string text;

    int mode() const {
        switch (kind) {
            case Reg: case FpAcc: return 0;
            case Deferred: return 1;
            case AutoInc: case Imm: return 2;
            case AutoIncDef: case Abs: return 3;
            case AutoDec: return 4;
            case AutoDecDef: return 5;
            case Index: case Rel: return 6;
            case IndexDef: case RelDef: return 7;
        }
        return 0;
    }
    int regField() const { return kind == Imm || kind == Abs || kind == Rel || kind == RelDef ? 7 : reg; }
    bool hasExtension() const { return kind == Index || kind == IndexDef || kind == Imm || kind == Abs || kind == Rel || kind == RelDef; }
};

// `(name)` with `name` a general register: that register's number, else -1.
int parenReg(const std::string &s) {
    if (s.size() < 3 || s.front() != '(' || s.back() != ')') return -1;
    return regNumber(trim(s.substr(1, s.size() - 2)));
}

Operand parseOperand(const std::string &raw) {
    Operand op;
    op.text = trim(raw);
    std::string t = op.text;
    if (t.empty()) fail("missing operand");
    bool deferred = false;
    if (t[0] == '@') {
        deferred = true;
        t = trim(t.substr(1));
        if (t.empty()) fail("'@' needs an operand");
    }
    if (t[0] == '#') {
        op.kind = deferred ? Operand::Abs : Operand::Imm;
        op.expr = parseExpr(t.substr(1));
        return op;
    }
    if (int r = regNumber(t); r >= 0) {
        op.kind = deferred ? Operand::Deferred : Operand::Reg;
        op.reg = r;
        return op;
    }
    if (int a = fpAccNumber(t); a >= 0) {
        if (deferred) fail("an FP accumulator can't be deferred");
        op.kind = Operand::FpAcc;
        op.reg = a;
        return op;
    }
    if (t.back() == '+' && parenReg(trim(t.substr(0, t.size() - 1))) >= 0) {
        op.kind = deferred ? Operand::AutoIncDef : Operand::AutoInc;
        op.reg = parenReg(trim(t.substr(0, t.size() - 1)));
        return op;
    }
    if (t[0] == '-' && parenReg(trim(t.substr(1))) >= 0) {
        op.kind = deferred ? Operand::AutoDecDef : Operand::AutoDec;
        op.reg = parenReg(trim(t.substr(1)));
        return op;
    }
    if (parenReg(t) >= 0) {
        op.reg = parenReg(t);
        if (deferred) {
            op.kind = Operand::IndexDef;
            op.expr = std::make_shared<Node>();
        } else {
            op.kind = Operand::Deferred;
        }
        return op;
    }
    if (t.back() == ')') {
        size_t open = t.rfind('(');
        if (open != std::string::npos && open > 0 && parenReg(t.substr(open)) >= 0) {
            op.kind = deferred ? Operand::IndexDef : Operand::Index;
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

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Dw, Db, Even, Instr, DebugLine } kind = None;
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
            if (regNumber(name) >= 0 || fpAccNumber(name) >= 0 || name == ".") {
                fail("'" + name + "' can't be a label");
            }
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
    if (m == "dw" || m == ".word" || m == "db" || m == ".byte") {
        line.kind = (m == "dw" || m == ".word") ? Line::Dw : Line::Db;
        if (rest.empty()) fail("'" + word + "' needs at least one value");
        for (const auto &item : splitOperands(rest)) line.data.push_back(parseExpr(item));
        return line;
    }
    if (m == "even" || m == ".even") {
        if (!rest.empty()) fail("'" + word + "' takes no operand");
        line.kind = Line::Even;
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

enum class Fmt {
    Double,       // op src,dst           (SS DD)
    SrcReg,       // op src,R             MUL DIV ASH ASHC (R SS)
    RegDst,       // op R,dst             XOR (R DD)
    Jsr,          // jsr R,dst            (R DD), dst not a register
    Rts,          // rts R
    Single,       // op dst               (DD)
    Jmp,          // jmp dst              dst not a register
    Branch,       // op label             8-bit word offset
    Sob,          // sob R,label          6-bit backward word offset
    Mark,         // mark N               0-63
    Spl,          // spl N                0-7
    Trap,         // emt/trap [N]         0-255
    None,         // no operand
    FpDst,        // op FDST              CLRF TSTF ABSF NEGF
    FpSrcAc,      // op FSRC,AC           AC 0-3
    FpAcDst,      // op AC,FDST           AC 0-3
    FpGenSrcAc,   // op SRC,AC            integer/exponent source
    FpAcGenDst,   // op AC,DST            integer/exponent destination
    GenSrc,       // op src               LDFPS
    GenDst,       // op dst               STFPS STST
};

struct OpInfo {
    uint16_t code;
    Fmt fmt;
};

const std::unordered_map<std::string, OpInfo> &opTable() {
    static const std::unordered_map<std::string, OpInfo> t = {
        {"mov", {0010000, Fmt::Double}},   {"movb", {0110000, Fmt::Double}}, {"cmp", {0020000, Fmt::Double}},
        {"cmpb", {0120000, Fmt::Double}},  {"bit", {0030000, Fmt::Double}},  {"bitb", {0130000, Fmt::Double}},
        {"bic", {0040000, Fmt::Double}},   {"bicb", {0140000, Fmt::Double}}, {"bis", {0050000, Fmt::Double}},
        {"bisb", {0150000, Fmt::Double}},  {"add", {0060000, Fmt::Double}},  {"sub", {0160000, Fmt::Double}},
        {"mul", {0070000, Fmt::SrcReg}},   {"div", {0071000, Fmt::SrcReg}},  {"ash", {0072000, Fmt::SrcReg}},
        {"ashc", {0073000, Fmt::SrcReg}},  {"xor", {0074000, Fmt::RegDst}},  {"jsr", {0004000, Fmt::Jsr}},
        {"rts", {0000200, Fmt::Rts}},      {"jmp", {0000100, Fmt::Jmp}},     {"swab", {0000300, Fmt::Single}},
        {"clr", {0005000, Fmt::Single}},   {"clrb", {0105000, Fmt::Single}}, {"com", {0005100, Fmt::Single}},
        {"comb", {0105100, Fmt::Single}},  {"inc", {0005200, Fmt::Single}},  {"incb", {0105200, Fmt::Single}},
        {"dec", {0005300, Fmt::Single}},   {"decb", {0105300, Fmt::Single}}, {"neg", {0005400, Fmt::Single}},
        {"negb", {0105400, Fmt::Single}},  {"adc", {0005500, Fmt::Single}},  {"adcb", {0105500, Fmt::Single}},
        {"sbc", {0005600, Fmt::Single}},   {"sbcb", {0105600, Fmt::Single}}, {"tst", {0005700, Fmt::Single}},
        {"tstb", {0105700, Fmt::Single}},  {"ror", {0006000, Fmt::Single}},  {"rorb", {0106000, Fmt::Single}},
        {"rol", {0006100, Fmt::Single}},   {"rolb", {0106100, Fmt::Single}}, {"asr", {0006200, Fmt::Single}},
        {"asrb", {0106200, Fmt::Single}},  {"asl", {0006300, Fmt::Single}},  {"aslb", {0106300, Fmt::Single}},
        {"mfpi", {0006500, Fmt::Single}},  {"mfpd", {0106500, Fmt::Single}}, {"mtpi", {0006600, Fmt::Single}},
        {"mtpd", {0106600, Fmt::Single}},  {"sxt", {0006700, Fmt::Single}},  {"mark", {0006400, Fmt::Mark}},
        {"spl", {0000230, Fmt::Spl}},      {"sob", {0077000, Fmt::Sob}},     {"br", {0000400, Fmt::Branch}},
        {"bne", {0001000, Fmt::Branch}},   {"beq", {0001400, Fmt::Branch}},  {"bge", {0002000, Fmt::Branch}},
        {"blt", {0002400, Fmt::Branch}},   {"bgt", {0003000, Fmt::Branch}},  {"ble", {0003400, Fmt::Branch}},
        {"bpl", {0100000, Fmt::Branch}},   {"bmi", {0100400, Fmt::Branch}},  {"bhi", {0101000, Fmt::Branch}},
        {"blos", {0101400, Fmt::Branch}},  {"bvc", {0102000, Fmt::Branch}},  {"bvs", {0102400, Fmt::Branch}},
        {"bcc", {0103000, Fmt::Branch}},   {"bhis", {0103000, Fmt::Branch}}, {"bcs", {0103400, Fmt::Branch}},
        {"blo", {0103400, Fmt::Branch}},   {"emt", {0104000, Fmt::Trap}},    {"trap", {0104400, Fmt::Trap}},
        {"halt", {0000000, Fmt::None}},    {"wait", {0000001, Fmt::None}},   {"rti", {0000002, Fmt::None}},
        {"bpt", {0000003, Fmt::None}},     {"iot", {0000004, Fmt::None}},    {"reset", {0000005, Fmt::None}},
        {"rtt", {0000006, Fmt::None}},     {"nop", {0000240, Fmt::None}},    {"clc", {0000241, Fmt::None}},
        {"clv", {0000242, Fmt::None}},     {"clz", {0000244, Fmt::None}},    {"cln", {0000250, Fmt::None}},
        {"ccc", {0000257, Fmt::None}},     {"sec", {0000261, Fmt::None}},    {"sev", {0000262, Fmt::None}},
        {"sez", {0000264, Fmt::None}},     {"sen", {0000270, Fmt::None}},    {"scc", {0000277, Fmt::None}},
        // FP11 floating point. The F and D spellings share one opcode: the FPS FD bit selects the
        // precision at run time (SETF/SETD), as do FL and FD for the integer conversions.
        {"cfcc", {0170000, Fmt::None}},    {"setf", {0170001, Fmt::None}},   {"seti", {0170002, Fmt::None}},
        {"setd", {0170011, Fmt::None}},    {"setl", {0170012, Fmt::None}},   {"ldfps", {0170100, Fmt::GenSrc}},
        {"stfps", {0170200, Fmt::GenDst}}, {"stst", {0170300, Fmt::GenDst}}, {"clrf", {0170400, Fmt::FpDst}},
        {"clrd", {0170400, Fmt::FpDst}},   {"tstf", {0170500, Fmt::FpDst}},  {"tstd", {0170500, Fmt::FpDst}},
        {"absf", {0170600, Fmt::FpDst}},   {"absd", {0170600, Fmt::FpDst}},  {"negf", {0170700, Fmt::FpDst}},
        {"negd", {0170700, Fmt::FpDst}},   {"mulf", {0171000, Fmt::FpSrcAc}}, {"muld", {0171000, Fmt::FpSrcAc}},
        {"modf", {0171400, Fmt::FpSrcAc}}, {"modd", {0171400, Fmt::FpSrcAc}}, {"addf", {0172000, Fmt::FpSrcAc}},
        {"addd", {0172000, Fmt::FpSrcAc}}, {"ldf", {0172400, Fmt::FpSrcAc}},  {"ldd", {0172400, Fmt::FpSrcAc}},
        {"subf", {0173000, Fmt::FpSrcAc}}, {"subd", {0173000, Fmt::FpSrcAc}}, {"cmpf", {0173400, Fmt::FpSrcAc}},
        {"cmpd", {0173400, Fmt::FpSrcAc}}, {"stf", {0174000, Fmt::FpAcDst}},  {"std", {0174000, Fmt::FpAcDst}},
        {"divf", {0174400, Fmt::FpSrcAc}}, {"divd", {0174400, Fmt::FpSrcAc}}, {"stexp", {0175000, Fmt::FpAcGenDst}},
        {"stcfi", {0175400, Fmt::FpAcGenDst}}, {"stcfl", {0175400, Fmt::FpAcGenDst}},
        {"stcdi", {0175400, Fmt::FpAcGenDst}}, {"stcdl", {0175400, Fmt::FpAcGenDst}},
        {"stcfd", {0176000, Fmt::FpAcDst}},    {"stcdf", {0176000, Fmt::FpAcDst}},
        {"ldexp", {0176400, Fmt::FpGenSrcAc}}, {"ldcif", {0177000, Fmt::FpGenSrcAc}},
        {"ldcid", {0177000, Fmt::FpGenSrcAc}}, {"ldclf", {0177000, Fmt::FpGenSrcAc}},
        {"ldcld", {0177000, Fmt::FpGenSrcAc}}, {"ldcdf", {0177400, Fmt::FpSrcAc}},
        {"ldcfd", {0177400, Fmt::FpSrcAc}},
    };
    return t;
}

// Real PDP-11 instructions that the PDP-11/70 doesn't implement, with the processors that do.
const std::unordered_map<std::string, std::string> &otherModelMnemonics() {
    static const std::unordered_map<std::string, std::string> m = [] {
        std::unordered_map<std::string, std::string> r;
        for (const char *s : {"mfps", "mtps"}) r[s] = "the LSI-11, 11/03, 11/04, 11/23 and 11/34A";
        r["mfpt"] = "the 11/24, 11/44 and later processors";
        r["csm"] = "the 11/44 and later processors";
        for (const char *s : {"tstset", "wrtlck"}) r[s] = "the J-11 (11/73, 11/83, 11/84, 11/93, 11/94)";
        for (const char *s : {"fadd", "fsub", "fmul", "fdiv"}) r[s] = "the FIS option of the 11/35, 11/40 and LSI-11";
        for (const char *s : {"med", "ldub", "xfc"}) r[s] = "the 11/60 (maintenance and writable control store)";
        for (const char *s : {"addn", "addp", "ashn", "ashp", "cmpc", "cmpn", "cmpp", "cvtln", "cvtlp", "cvtnl",
                              "cvtnp", "cvtpl", "cvtpn", "divp", "locc", "matc", "movc", "movrc", "movtc", "mulp",
                              "scanc", "skpc", "spanc", "subn", "subp", "l2d0", "l2d1", "l2d2", "l2d3", "l2d4",
                              "l2d5", "l2d6", "l2d7", "l3d0", "l3d1", "l3d2", "l3d3", "l3d4", "l3d5", "l3d6",
                              "l3d7"}) {
            r[s] = "the Commercial Instruction Set (CIS) option of the 11/23, 11/24 and 11/44";
        }
        return r;
    }();
    return m;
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
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                throw std::runtime_error("Pdp11Assembler: " + withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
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
                for (const auto &e : line.data) emitAbsWord(eval(e), "data word");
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
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({here(), line.debugLine});
                return;
        }
    }

    void requireEven(const char *what) {
        if (here() % 2) fail(std::string(what) + " can't start at an odd address (use 'even')");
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

    // A word holding a value or an absolute address: immediate, absolute, index displacement
    // and `dw` words. In object mode a label gets a ".." base-shift relocation and an undefined
    // symbol one naming it, with any constant left in the word as the addend.
    void emitAbsWord(const Value &v, const std::string &what) {
        if (stage_ == 2) {
            if (allowExternal_) {
                bool relocatable = (v.local == 1 && v.extSign == 0) || (v.local == 0 && v.extSign == 1);
                if (!v.absolute() && !relocatable) fail("this " + what + " can't be relocated");
                if (v.local == 1) relocations_.push_back({offset_, "..", kPdp11RelocAbs16});
                if (v.extSign == 1) relocations_.push_back({offset_, v.ext, kPdp11RelocAbs16});
            }
            if (v.absolute() && (v.v < -32768 || v.v > 0xFFFF)) {
                fail(what + " " + std::to_string(v.v) + " doesn't fit in 16 bits");
            }
        }
        emit16(static_cast<uint16_t>(v.v));
    }

    // A PC-relative (mode 67/77) word: the displacement from the address after the word. In
    // object mode a reference to a named label or an undefined symbol is relocated (the word
    // holds the constant addend), so it stays right however the linker places sections.
    void emitRelWord(const Value &target) {
        uint32_t next = here() + 2;
        if (stage_ == 2 && allowExternal_) {
            if (target.extSign == 1 && target.local == 0) {
                relocations_.push_back({offset_, target.ext, kPdp11RelocRel16});
                emit16(static_cast<uint16_t>(target.v));
                return;
            }
            if (target.local == 1 && target.extSign == 0 && !target.localSym.empty()) {
                relocations_.push_back({offset_, target.localSym, kPdp11RelocRel16});
                emit16(static_cast<uint16_t>(target.v - target.localBase));
                return;
            }
            if (target.extSign != 0 || (target.local != 1 && target.local != 0)) fail("this address can't be relocated");
            if (target.local == 0) fail("a PC-relative operand needs an address in this program, not a number (use '@#')");
        }
        if (stage_ == 2 && target.absolute() && (target.v < 0 || target.v > 0xFFFF)) {
            fail("address " + std::to_string(target.v) + " is outside 0-65535");
        }
        emit16(static_cast<uint16_t>(target.v - static_cast<int64_t>(next)));
    }

    void emitExtension(const Operand &op) {
        switch (op.kind) {
            case Operand::Imm: emitAbsWord(eval(op.expr), "immediate"); return;
            case Operand::Abs: emitAbsWord(eval(op.expr), "absolute address"); return;
            case Operand::Index:
            case Operand::IndexDef: emitAbsWord(eval(op.expr), "index"); return;
            case Operand::Rel:
            case Operand::RelDef: emitRelWord(eval(op.expr)); return;
            default: return;
        }
    }

    static uint16_t eaField(const Operand &op) { return static_cast<uint16_t>((op.mode() << 3) | op.regField()); }

    // A general (CPU) operand: anything but an FP accumulator.
    static void requireGeneral(const Operand &op, const std::string &m) {
        if (op.kind == Operand::FpAcc) fail("'" + m + "' can't use FP accumulator '" + op.text + "'");
    }
    static int requireReg(const Operand &op, const std::string &m) {
        if (op.kind != Operand::Reg) fail("'" + m + "' needs a general register here, not '" + op.text + "'");
        return op.reg;
    }
    // An FSRC/FDST operand: mode 0 names an accumulator (ac0-ac5) rather than a general register.
    static void requireFloat(const Operand &op, const std::string &m) {
        if (op.kind == Operand::Reg) fail("'" + m + "' needs an FP accumulator (ac0-ac5) in place of '" + op.text + "'");
    }
    // The AC field of a two-operand FP11 instruction holds only ac0-ac3.
    static int requireAcField(const Operand &op, const std::string &m) {
        if (op.kind != Operand::FpAcc) fail("'" + m + "' needs an FP accumulator (ac0-ac3) here, not '" + op.text + "'");
        if (op.reg > 3) fail("'" + m + "' can only use ac0-ac3 as its accumulator operand, not '" + op.text + "'");
        return op.reg;
    }

    void requireCount(const std::vector<Operand> &ops, size_t n, const std::string &m) {
        if (ops.size() == n) return;
        if (n == 0) fail("'" + m + "' takes no operand");
        fail("'" + m + "' takes " + std::to_string(n) + (n == 1 ? " operand" : " operands") + ", not " +
             std::to_string(ops.size()));
    }

    int64_t smallNumber(const Operand &op, const std::string &m, int64_t lo, int64_t hi) {
        if (op.kind != Operand::Rel) fail("'" + m + "' needs a number, not '" + op.text + "'");
        Value v = eval(op.expr);
        if (stage_ == 1 && !v.known) return 0;
        if (!v.absolute()) fail("'" + m + "' needs a number, not an address");
        if (v.v < lo || v.v > hi) {
            fail("'" + m + "' operand " + std::to_string(v.v) + " is outside " + std::to_string(lo) + ".." + std::to_string(hi));
        }
        return v.v;
    }

    // A branch target's word offset from the next instruction; checked only in pass 2.
    int64_t branchOffset(const Operand &op, const std::string &m) {
        if (op.kind != Operand::Rel) fail("'" + m + "' needs a label as its target, not '" + op.text + "'");
        Value v = eval(op.expr);
        if (stage_ == 1) return 0;
        if (allowExternal_ && !(v.local == 1 && v.extSign == 0)) fail("'" + m + "' target must be a label in this object");
        int64_t delta = v.v - static_cast<int64_t>(here() + 2);
        if (delta % 2) fail("'" + m + "' target is at an odd address");
        return delta / 2;
    }

    void encodeInstr(const std::string &m, const std::vector<Operand> &ops) {
        auto it = opTable().find(m);
        if (it == opTable().end()) {
            auto other = otherModelMnemonics().find(m);
            if (other != otherModelMnemonics().end()) {
                fail("'" + m + "' isn't a PDP-11/70 instruction (it's on " + other->second + ")");
            }
            fail("unknown instruction '" + m + "'");
        }
        uint16_t code = it->second.code;
        switch (it->second.fmt) {
            case Fmt::Double: {
                requireCount(ops, 2, m);
                requireGeneral(ops[0], m);
                requireGeneral(ops[1], m);
                emit16(static_cast<uint16_t>(code | (eaField(ops[0]) << 6) | eaField(ops[1])));
                emitExtension(ops[0]);
                emitExtension(ops[1]);
                return;
            }
            case Fmt::SrcReg: {
                requireCount(ops, 2, m);
                requireGeneral(ops[0], m);
                int r = requireReg(ops[1], m);
                if (m == "div" && r % 2) fail("'div' needs an even register (the dividend is R,R+1), not '" + ops[1].text + "'");
                emit16(static_cast<uint16_t>(code | (r << 6) | eaField(ops[0])));
                emitExtension(ops[0]);
                return;
            }
            case Fmt::RegDst:
            case Fmt::Jsr: {
                requireCount(ops, 2, m);
                int r = requireReg(ops[0], m);
                requireGeneral(ops[1], m);
                if (it->second.fmt == Fmt::Jsr && ops[1].kind == Operand::Reg) {
                    fail("'jsr' can't jump to a register (mode 0 traps); use '(" + ops[1].text + ")'");
                }
                emit16(static_cast<uint16_t>(code | (r << 6) | eaField(ops[1])));
                emitExtension(ops[1]);
                return;
            }
            case Fmt::Rts:
                requireCount(ops, 1, m);
                emit16(static_cast<uint16_t>(code | requireReg(ops[0], m)));
                return;
            case Fmt::Single:
            case Fmt::Jmp:
            case Fmt::GenSrc:
            case Fmt::GenDst:
                requireCount(ops, 1, m);
                requireGeneral(ops[0], m);
                if (it->second.fmt == Fmt::Jmp && ops[0].kind == Operand::Reg) {
                    fail("'jmp' can't jump to a register (mode 0 traps); use '(" + ops[0].text + ")'");
                }
                emit16(static_cast<uint16_t>(code | eaField(ops[0])));
                emitExtension(ops[0]);
                return;
            case Fmt::Branch: {
                requireCount(ops, 1, m);
                int64_t off = branchOffset(ops[0], m);
                if (off < -128 || off > 127) fail("'" + m + "' target is out of range (" + std::to_string(off) + " words; -128..127)");
                emit16(static_cast<uint16_t>(code | (off & 0xFF)));
                return;
            }
            case Fmt::Sob: {
                requireCount(ops, 2, m);
                int r = requireReg(ops[0], m);
                int64_t off = -branchOffset(ops[1], m);
                if (off < 0 || off > 63) {
                    fail("'sob' target must be 0..63 words back from the next instruction (" + std::to_string(off) + ")");
                }
                emit16(static_cast<uint16_t>(code | (r << 6) | off));
                return;
            }
            case Fmt::Mark:
                requireCount(ops, 1, m);
                emit16(static_cast<uint16_t>(code | smallNumber(ops[0], m, 0, 63)));
                return;
            case Fmt::Spl:
                requireCount(ops, 1, m);
                emit16(static_cast<uint16_t>(code | smallNumber(ops[0], m, 0, 7)));
                return;
            case Fmt::Trap:
                if (ops.size() > 1) requireCount(ops, 1, m);
                emit16(static_cast<uint16_t>(code | (ops.empty() ? 0 : smallNumber(ops[0], m, 0, 255))));
                return;
            case Fmt::None:
                requireCount(ops, 0, m);
                emit16(code);
                return;
            case Fmt::FpDst:
                requireCount(ops, 1, m);
                requireFloat(ops[0], m);
                emit16(static_cast<uint16_t>(code | eaField(ops[0])));
                emitExtension(ops[0]);
                return;
            case Fmt::FpSrcAc:
            case Fmt::FpGenSrcAc: {
                requireCount(ops, 2, m);
                if (it->second.fmt == Fmt::FpSrcAc) {
                    requireFloat(ops[0], m);
                } else {
                    requireGeneral(ops[0], m);
                }
                int ac = requireAcField(ops[1], m);
                emit16(static_cast<uint16_t>(code | (ac << 6) | eaField(ops[0])));
                emitExtension(ops[0]);
                return;
            }
            case Fmt::FpAcDst:
            case Fmt::FpAcGenDst: {
                requireCount(ops, 2, m);
                int ac = requireAcField(ops[0], m);
                if (it->second.fmt == Fmt::FpAcDst) {
                    requireFloat(ops[1], m);
                } else {
                    requireGeneral(ops[1], m);
                }
                emit16(static_cast<uint16_t>(code | (ac << 6) | eaField(ops[1])));
                emitExtension(ops[1]);
                return;
            }
        }
    }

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
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kPdp11CoffMachine;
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
        throw std::runtime_error("Pdp11Assembler: " + e.msg);
    }
}

}  // namespace

std::string assemblePdp11(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assemblePdp11DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assemblePdp11Object(const std::string &asmText) {
    std::vector<Line> lines = parseOrThrow(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
