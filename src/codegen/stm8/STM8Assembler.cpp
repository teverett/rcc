#include "STM8Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <map>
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
[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("STM8Assembler: " + msg); }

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

std::string hexStr(int64_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << std::uppercase << v;
    return o.str();
}

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

bool isRegisterName(const std::string &l) {
    static const std::unordered_set<std::string> regs = {"a", "x", "y", "sp", "xl", "xh", "yl", "yh", "cc"};
    return regs.count(l) != 0;
}

// --- Expressions -----------------------------------------------------------

struct Tok {
    enum Kind { Num, Ident, Op } kind;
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
    if (l[0] == '$') return digitsIn(l.substr(1), 16);
    if (l[0] == '%') return digitsIn(l.substr(1), 2);
    if (l.size() > 2 && l[0] == '0' && l[1] == 'x') return digitsIn(l.substr(2), 16);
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
        } else if (std::isdigit(static_cast<unsigned char>(c)) ||
                   ((c == '$' || c == '%') && i + 1 < s.size() && std::isxdigit(static_cast<unsigned char>(s[i + 1])))) {
            size_t j = i + 1;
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
        } else if (c == '+' || c == '-' || c == '(' || c == ')' || c == '~') {
            out.push_back({Tok::Op, std::string(1, c)});
            i++;
        } else {
            bad(std::string("unexpected character '") + c + "'");
        }
    }
    if (out.empty()) bad("missing expression");
    return out;
}

bool namesSymbol(const std::vector<Tok> &toks) {
    for (const auto &t : toks) {
        if (t.kind == Tok::Ident) return true;
    }
    return false;
}

// A relocatable value: `Code`/`Data` are offsets from this object's own flash/RAM base (object
// mode only), `Ext` an undefined symbol the linker resolves.
enum class Rel { Abs, Code, Data, Ext };
struct Val {
    int64_t v = 0;
    Rel rel = Rel::Abs;
    std::string sym;
};

// --- Operands and lines ----------------------------------------------------

struct Operand {
    enum Kind { Reg, Imm, Dir, Idx, Ptr, PtrIdx } kind = Dir;
    std::string reg;    // Reg: the register; Idx/PtrIdx: the index register (x, y or sp)
    std::vector<Tok> expr;  // Imm/Dir: the value; Idx: the offset (empty for "(x)"); Ptr/PtrIdx: the pointer
    char ptrSize = 0;   // Ptr/PtrIdx: 'w', 'e', or 0 when not written
    std::string text;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, Ram, Db, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;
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

std::vector<std::string> splitTopLevel(const std::string &s) {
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
        if (depth < 0) bad("unbalanced brackets in '" + s + "'");
        if (depth == 0 && c == ',') {
            out.push_back(trim(cur));
            cur.clear();
            continue;
        }
        cur += c;
    }
    if (depth != 0) bad("unbalanced brackets in '" + s + "'");
    out.push_back(trim(cur));
    for (const auto &o : out) {
        if (o.empty()) bad("empty operand");
    }
    return out;
}

// True if `s` is `open ... close` with the first `open` matched by the last character.
bool enclosedBy(const std::string &s, char open, char close) {
    if (s.size() < 2 || s.front() != open || s.back() != close) return false;
    int depth = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '(' || s[i] == '[') depth++;
        if (s[i] == ')' || s[i] == ']') depth--;
        if (depth == 0 && i + 1 < s.size()) return false;
    }
    return true;
}

// `[ptr]`, `[ptr.w]` or `[ptr.e]`.
void parsePointer(const std::string &text, Operand &op) {
    std::string inner = trim(text.substr(1, text.size() - 2));
    if (inner.size() > 2 && inner[inner.size() - 2] == '.') {
        char sz = static_cast<char>(std::tolower(static_cast<unsigned char>(inner.back())));
        if (sz != 'w' && sz != 'e') bad("pointer size suffix must be .w or .e in '" + text + "'");
        op.ptrSize = sz;
        inner = trim(inner.substr(0, inner.size() - 2));
    }
    if (isRegisterName(lower(inner))) bad("'" + text + "': a register can't be a memory pointer");
    op.expr = tokenize(inner);
}

Operand parseOperand(const std::string &text) {
    Operand op;
    op.text = text;
    std::string l = lower(text);
    if (isRegisterName(l)) {
        op.kind = Operand::Reg;
        op.reg = l;
        return op;
    }
    if (text[0] == '#') {
        op.kind = Operand::Imm;
        std::string v = trim(text.substr(1));
        if (isRegisterName(lower(v))) bad("'" + text + "': a register can't be an immediate");
        op.expr = tokenize(v);
        return op;
    }
    if (enclosedBy(text, '[', ']')) {
        op.kind = Operand::Ptr;
        parsePointer(text, op);
        return op;
    }
    if (enclosedBy(text, '(', ')')) {
        std::vector<std::string> parts = splitTopLevel(text.substr(1, text.size() - 2));
        if (parts.size() == 1 && isRegisterName(lower(parts[0]))) {
            std::string r = lower(parts[0]);
            if (r != "x" && r != "y") bad("'" + text + "': only x and y can index without an offset");
            op.kind = Operand::Idx;
            op.reg = r;
            return op;
        }
        if (parts.size() == 2) {
            std::string r = lower(parts[1]);
            if (r != "x" && r != "y" && r != "sp") bad("'" + text + "': the index register must be x, y or sp");
            op.reg = r;
            if (enclosedBy(parts[0], '[', ']')) {
                if (r == "sp") bad("'" + text + "': indirect indexed addressing only indexes by x or y");
                op.kind = Operand::PtrIdx;
                parsePointer(parts[0], op);
            } else {
                if (isRegisterName(lower(parts[0]))) bad("'" + text + "': the offset must be a value, not a register");
                op.kind = Operand::Idx;
                op.expr = tokenize(parts[0]);
            }
            return op;
        }
        if (parts.size() > 2) bad("'" + text + "': too many parts in an indexed operand");
    }
    if (text.find('[') != std::string::npos) bad("malformed operand '" + text + "'");
    op.kind = Operand::Dir;
    op.expr = tokenize(text);
    return op;
}

bool isDirective(const std::string &m) {
    return m == "org" || m == "ram" || m == "db" || m == "dw" || m == "__line";
}

bool isKnownMnemonic(const std::string &m);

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
        if (isRegisterName(lower(name))) bad("'" + name + "' is a register name and can't be a label");
        line.labels.push_back(name);
        s = trim(s.substr(j + 1));
    }
    if (s.empty()) return line;

    size_t i = 0;
    while (i < s.size() && isIdentChar(s[i])) i++;
    if (i == 0) bad("expected a mnemonic");
    std::string first = s.substr(0, i);
    std::string rest = trim(s.substr(i));
    if (!rest.empty() && rest[0] == '=') bad("'='-style equates aren't supported; use a label");

    line.mnemonic = lower(first);
    if (!isDirective(line.mnemonic) && !isKnownMnemonic(line.mnemonic)) bad("unknown instruction '" + line.mnemonic + "'");
    if (!rest.empty()) {
        for (const auto &o : splitTopLevel(rest)) line.operands.push_back(parseOperand(o));
    }
    if (line.mnemonic == "org") {
        line.kind = Line::Org;
    } else if (line.mnemonic == "ram") {
        line.kind = Line::Ram;
    } else if (line.mnemonic == "db") {
        line.kind = Line::Db;
    } else if (line.mnemonic == "dw") {
        line.kind = Line::Dw;
    } else if (line.mnemonic == "__line") {
        if (line.operands.size() != 1 || line.operands[0].kind != Operand::Dir || line.operands[0].expr.size() != 1 ||
            line.operands[0].expr[0].kind != Tok::Num) {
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

// --- Addressing modes --------------------------------------------------------

// The memory addressing modes of PM0044 chapter 6. `S`/`L` are the short (8-bit) and long
// (16-bit) address/offset variants; P* are pointer-indirect modes ([ptr.w]), PE* the .e ones.
enum class Mode {
    Imm, Short, Long, Ext, X0, XS, XL, XE, Y0, YS, YL, YE, SP, PS, PL, PSX, PLX, PSY, PLY, PE, PEX, PEY,
};

int fieldBytes(Mode m) {
    switch (m) {
        case Mode::Short: case Mode::XS: case Mode::YS: case Mode::SP: case Mode::PS: case Mode::PSX: case Mode::PSY:
            return 1;
        case Mode::Long: case Mode::XL: case Mode::YL: case Mode::PL: case Mode::PLX: case Mode::PLY: case Mode::PE:
        case Mode::PEX: case Mode::PEY:
            return 2;
        case Mode::Ext: case Mode::XE: case Mode::YE:
            return 3;
        case Mode::X0: case Mode::Y0:
            return 0;
        case Mode::Imm:
            return -1;
    }
    return 0;
}

// The next-larger form a short numeric address falls back to when an instruction has no short form.
bool widen(Mode &m) {
    switch (m) {
        case Mode::Short: m = Mode::Long; return true;
        case Mode::XS: m = Mode::XL; return true;
        case Mode::YS: m = Mode::YL; return true;
        case Mode::PS: m = Mode::PL; return true;
        case Mode::PSX: m = Mode::PLX; return true;
        case Mode::PSY: m = Mode::PLY; return true;
        default: return false;
    }
}

using Table = std::vector<std::pair<Mode, std::vector<uint8_t>>>;

const std::vector<uint8_t> *find(const Table &t, Mode m) {
    for (const auto &e : t) {
        if (e.first == m) return &e.second;
    }
    return nullptr;
}

// Byte ALU source operand (ADC/ADD/AND/BCP/CP/LD/OR/SBC/SUB/XOR A,src): low nibble `n`, and the
// (shortoff,SP) form's own opcode.
Table aluTable(uint8_t n, uint8_t spOp, bool hasImm) {
    Table t = {
        {Mode::Short, {static_cast<uint8_t>(0xB0 | n)}},
        {Mode::Long, {static_cast<uint8_t>(0xC0 | n)}},
        {Mode::X0, {static_cast<uint8_t>(0xF0 | n)}},
        {Mode::XS, {static_cast<uint8_t>(0xE0 | n)}},
        {Mode::XL, {static_cast<uint8_t>(0xD0 | n)}},
        {Mode::Y0, {0x90, static_cast<uint8_t>(0xF0 | n)}},
        {Mode::YS, {0x90, static_cast<uint8_t>(0xE0 | n)}},
        {Mode::YL, {0x90, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::SP, {spOp}},
        {Mode::PS, {0x92, static_cast<uint8_t>(0xC0 | n)}},
        {Mode::PL, {0x72, static_cast<uint8_t>(0xC0 | n)}},
        {Mode::PSX, {0x92, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::PLX, {0x72, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::PSY, {0x91, static_cast<uint8_t>(0xD0 | n)}},
    };
    if (hasImm) t.push_back({Mode::Imm, {static_cast<uint8_t>(0xA0 | n)}});
    return t;
}

// Byte read-modify-write operand (NEG/CPL/SRL/RRC/SRA/SLL/RLC/DEC/INC/TNZ/SWAP/CLR dst).
Table rmwTable(uint8_t n) {
    return {
        {Mode::Short, {static_cast<uint8_t>(0x30 | n)}},
        {Mode::Long, {0x72, static_cast<uint8_t>(0x50 | n)}},
        {Mode::X0, {static_cast<uint8_t>(0x70 | n)}},
        {Mode::XS, {static_cast<uint8_t>(0x60 | n)}},
        {Mode::XL, {0x72, static_cast<uint8_t>(0x40 | n)}},
        {Mode::Y0, {0x90, static_cast<uint8_t>(0x70 | n)}},
        {Mode::YS, {0x90, static_cast<uint8_t>(0x60 | n)}},
        {Mode::YL, {0x90, static_cast<uint8_t>(0x40 | n)}},
        {Mode::SP, {n}},
        {Mode::PS, {0x92, static_cast<uint8_t>(0x30 | n)}},
        {Mode::PL, {0x72, static_cast<uint8_t>(0x30 | n)}},
        {Mode::PSX, {0x92, static_cast<uint8_t>(0x60 | n)}},
        {Mode::PLX, {0x72, static_cast<uint8_t>(0x60 | n)}},
        {Mode::PSY, {0x91, static_cast<uint8_t>(0x60 | n)}},
    };
}

// CALL/JP dst: low nibble D/C.
Table jumpTable(uint8_t n) {
    return {
        {Mode::Long, {static_cast<uint8_t>(0xC0 | n)}},
        {Mode::X0, {static_cast<uint8_t>(0xF0 | n)}},
        {Mode::XS, {static_cast<uint8_t>(0xE0 | n)}},
        {Mode::XL, {static_cast<uint8_t>(0xD0 | n)}},
        {Mode::Y0, {0x90, static_cast<uint8_t>(0xF0 | n)}},
        {Mode::YS, {0x90, static_cast<uint8_t>(0xE0 | n)}},
        {Mode::YL, {0x90, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::PS, {0x92, static_cast<uint8_t>(0xC0 | n)}},
        {Mode::PL, {0x72, static_cast<uint8_t>(0xC0 | n)}},
        {Mode::PSX, {0x92, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::PLX, {0x72, static_cast<uint8_t>(0xD0 | n)}},
        {Mode::PSY, {0x91, static_cast<uint8_t>(0xD0 | n)}},
    };
}

const std::unordered_map<std::string, uint8_t> &aluNibbles() {
    static const std::unordered_map<std::string, uint8_t> m = {
        {"sub", 0x0}, {"cp", 0x1}, {"sbc", 0x2}, {"and", 0x4}, {"bcp", 0x5},
        {"xor", 0x8}, {"adc", 0x9}, {"or", 0xA},  {"add", 0xB},
    };
    return m;
}

const std::unordered_map<std::string, uint8_t> &rmwNibbles() {
    static const std::unordered_map<std::string, uint8_t> m = {
        {"neg", 0x0}, {"cpl", 0x3}, {"srl", 0x4}, {"rrc", 0x6}, {"sra", 0x7}, {"sll", 0x8}, {"sla", 0x8},
        {"rlc", 0x9}, {"dec", 0xA}, {"inc", 0xC}, {"tnz", 0xD}, {"swap", 0xE}, {"clr", 0xF},
    };
    return m;
}

const std::unordered_map<std::string, uint8_t> &wordRegOps() {
    static const std::unordered_map<std::string, uint8_t> m = {
        {"negw", 0x50}, {"cplw", 0x53}, {"srlw", 0x54}, {"rrcw", 0x56}, {"sraw", 0x57}, {"sllw", 0x58},
        {"slaw", 0x58}, {"rlcw", 0x59}, {"decw", 0x5A}, {"incw", 0x5C}, {"tnzw", 0x5D}, {"swapw", 0x5E},
        {"clrw", 0x5F},
    };
    return m;
}

const std::unordered_map<std::string, std::vector<uint8_t>> &inherentOps() {
    static const std::unordered_map<std::string, std::vector<uint8_t>> m = {
        {"break", {0x8B}}, {"ccf", {0x8C}}, {"halt", {0x8E}}, {"iret", {0x80}}, {"nop", {0x9D}},
        {"rcf", {0x98}},   {"ret", {0x81}}, {"retf", {0x87}}, {"rim", {0x9A}},  {"rvf", {0x9C}},
        {"scf", {0x99}},   {"sim", {0x9B}}, {"trap", {0x83}}, {"wfe", {0x72, 0x8F}}, {"wfi", {0x8F}},
    };
    return m;
}

const std::unordered_map<std::string, std::vector<uint8_t>> &relJumps() {
    static const std::unordered_map<std::string, std::vector<uint8_t>> m = {
        {"jra", {0x20}},   {"jrt", {0x20}},   {"jrf", {0x21}},   {"jrugt", {0x22}}, {"jrule", {0x23}},
        {"jrnc", {0x24}},  {"jruge", {0x24}}, {"jrc", {0x25}},   {"jrult", {0x25}}, {"jrne", {0x26}},
        {"jreq", {0x27}},  {"jrnv", {0x28}},  {"jrv", {0x29}},   {"jrpl", {0x2A}},  {"jrmi", {0x2B}},
        {"jrsgt", {0x2C}}, {"jrsle", {0x2D}}, {"jrsge", {0x2E}}, {"jrslt", {0x2F}}, {"jrnh", {0x90, 0x28}},
        {"jrh", {0x90, 0x29}}, {"jrnm", {0x90, 0x2C}}, {"jrm", {0x90, 0x2D}}, {"jril", {0x90, 0x2E}},
        {"jrih", {0x90, 0x2F}}, {"callr", {0xAD}},
    };
    return m;
}

bool isKnownMnemonic(const std::string &m) {
    static const std::unordered_set<std::string> others = {
        "ld",   "ldw",  "ldf",   "cpw",   "addw",  "subw", "mov",  "call", "jp",   "callf", "jpf",  "int",
        "push", "pop",  "pushw", "popw",  "mul",   "div",  "divw", "rlwa", "rrwa", "exg",   "exgw", "bset",
        "bres", "bcpl", "bccm",  "btjt",  "btjf",
    };
    return others.count(m) || inherentOps().count(m) || relJumps().count(m) || aluNibbles().count(m) ||
           rmwNibbles().count(m) || wordRegOps().count(m);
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
// Every instruction's size follows from its mnemonic and operand syntax alone (see the header on
// short versus long addresses), never from a symbol's value, so pass 1 only collects label
// addresses for pass 2.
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
            orgSeen_ = false;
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
            if (!dataLabels_.count(name)) out[name] = static_cast<uint32_t>(s.value);
        }
        return out;
    }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    uint32_t dataSize() const { return dataCursor_; }
    const std::unordered_map<std::string, uint32_t> &dataLabels() const { return dataLabels_; }

   private:
    void define(const std::string &name, int64_t value, Rel rel) {
        if (!defined_.insert(name).second) bad("symbol '" + name + "' is defined more than once");
        syms_[name] = {value, rel};
    }

    void processLine(const Line &line) {
        if (line.kind != Line::Ram) {
            for (const auto &lbl : line.labels) define(lbl, orgBase_ + offset_, objectMode_ ? Rel::Code : Rel::Abs);
        }
        instrStart_ = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Org: {
                if (line.operands.size() != 1 || line.operands[0].kind != Operand::Dir) bad("'org' needs one address");
                if (offset_ != 0 || orgSeen_) bad("'org' must come once, before any code");
                Val v = eval(line.operands[0].expr);
                if (v.rel != Rel::Abs || v.v < 0 || v.v > 0xFFFF) bad("'org' needs a fixed address 0-0xFFFF");
                orgBase_ = static_cast<uint32_t>(v.v);
                orgSeen_ = true;
                return;
            }
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
            case Line::Ram: {
                if (line.operands.size() != 1 || line.operands[0].kind != Operand::Dir) bad("'ram' needs one byte count");
                if (line.labels.empty()) bad("'ram' reserves storage for a label, so it needs one");
                Val v = eval(line.operands[0].expr);
                if (v.rel != Rel::Abs || v.v < 0 || v.v > 0x10000) bad("'ram' needs a fixed byte count");
                for (const auto &lbl : line.labels) {
                    define(lbl, (objectMode_ ? 0 : kSTM8RamBase) + dataCursor_, objectMode_ ? Rel::Data : Rel::Abs);
                    dataLabels_[lbl] = (objectMode_ ? 0 : kSTM8RamBase) + dataCursor_;
                }
                dataCursor_ += static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Db:
                if (line.operands.empty()) bad("'db' needs at least one value");
                for (const auto &op : line.operands) {
                    if (op.kind != Operand::Dir) bad("'db' takes plain values, not '" + op.text + "'");
                    emitByte(eval(op.expr), false, op.text);
                }
                return;
            case Line::Dw:
                if (line.operands.empty()) bad("'dw' needs at least one value");
                for (const auto &op : line.operands) {
                    if (op.kind != Operand::Dir) bad("'dw' takes plain values, not '" + op.text + "'");
                    field16(eval(op.expr), false, op.text);
                }
                return;
            case Line::Instr:
                encode(line.mnemonic, line.operands);
                return;
        }
    }

    // --- expression evaluation ------------------------------------------

    Val lookup(const std::string &name) {
        if (isRegisterName(lower(name))) bad("register '" + name + "' can't be used in an expression");
        if (auto it = syms_.find(name); it != syms_.end() && (stage_ == 2 || defined_.count(name))) {
            return {it->second.value, it->second.rel, name};
        }
        if (stage_ == 1) return {0, Rel::Abs, ""};
        if (objectMode_) return {0, Rel::Ext, name};
        bad("undefined symbol '" + name + "'");
    }

    struct Parser {
        Assembler &a;
        const std::vector<Tok> &t;
        size_t i;

        bool atOp(char c) const { return i < t.size() && t[i].kind == Tok::Op && t[i].text[0] == c; }

        Val primary() {
            if (i >= t.size()) bad("incomplete expression");
            const Tok &k = t[i++];
            if (k.kind == Tok::Num) return {k.value, Rel::Abs, ""};
            if (k.kind == Tok::Ident) return a.lookup(k.text);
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

    Val eval(const std::vector<Tok> &toks) {
        Parser p{*this, toks, 0};
        Val v = p.sum();
        if (p.i != toks.size()) bad("unexpected '" + toks[p.i].text + "' in expression");
        return v;
    }

    // --- operand fields ----------------------------------------------------

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_++;
    }

    void emitBytes(const std::vector<uint8_t> &bs) {
        for (uint8_t b : bs) emit8(b);
    }

    // An 8-bit field: an address/offset (0-255) or an immediate (-128..255).
    void emitByte(const Val &v, bool isAddress, const std::string &text) {
        if (v.rel != Rel::Abs) {
            if (stage_ == 2) bad("'" + text + "' is a relocatable address and can't fit an 8-bit field");
        } else if (stage_ == 2 && (v.v < (isAddress ? 0 : -128) || v.v > 0xFF)) {
            bad(std::string(isAddress ? "address/offset " : "value ") + "'" + text + "' (" + std::to_string(v.v) +
                ") is out of range " + (isAddress ? "0-255" : "-128..255"));
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
    }

    void relocate(const Val &v, uint16_t kind) {
        if (v.rel == Rel::Abs || stage_ != 2) return;
        const std::string &name = v.rel == Rel::Code ? ".." : v.rel == Rel::Data ? "..d" : v.sym;
        relocations_.push_back({offset_, name, kind});
    }

    void field16(const Val &v, bool isAddress, const std::string &text) {
        if (v.rel == Rel::Abs && stage_ == 2 && (v.v < (isAddress ? 0 : -32768) || v.v > 0xFFFF)) {
            bad(std::string(isAddress ? "address/offset " : "value ") + "'" + text + "' (" + std::to_string(v.v) +
                ") is out of range " + (isAddress ? "0-0xFFFF" : "-32768..65535"));
        }
        relocate(v, kSTM8RelocAbs16);
        uint16_t f = static_cast<uint16_t>(v.v);
        emit8(static_cast<uint8_t>(f >> 8));
        emit8(static_cast<uint8_t>(f & 0xFF));
    }

    void field24(const Val &v, const std::string &text) {
        if (v.rel == Rel::Abs && stage_ == 2 && (v.v < 0 || v.v > 0xFFFFFF)) {
            bad("extended address '" + text + "' (" + std::to_string(v.v) + ") is out of range 0-0xFFFFFF");
        }
        relocate(v, kSTM8RelocAbs24);
        uint32_t f = static_cast<uint32_t>(v.v) & 0xFFFFFF;
        emit8(static_cast<uint8_t>(f >> 16));
        emit8(static_cast<uint8_t>((f >> 8) & 0xFF));
        emit8(static_cast<uint8_t>(f & 0xFF));
    }

    // A short (8-bit) address only when the operand is made of numbers alone and fits a byte.
    static bool shortSyntax(const std::vector<Tok> &expr, const Val &v) {
        return !namesSymbol(expr) && v.rel == Rel::Abs && v.v >= 0 && v.v <= 0xFF;
    }

    // Classifies a memory operand into its PM0044 addressing mode (the short variant when the
    // operand allows it; encodeMem() widens it when the instruction has no short form).
    Mode memMode(const Operand &op, bool extended) {
        switch (op.kind) {
            case Operand::Imm: return Mode::Imm;
            case Operand::Dir: {
                if (extended) return Mode::Ext;
                return shortSyntax(op.expr, eval(op.expr)) ? Mode::Short : Mode::Long;
            }
            case Operand::Idx: {
                if (op.reg == "sp") return Mode::SP;
                bool x = op.reg == "x";
                if (op.expr.empty()) return x ? Mode::X0 : Mode::Y0;
                if (extended) return x ? Mode::XE : Mode::YE;
                bool s = shortSyntax(op.expr, eval(op.expr));
                return x ? (s ? Mode::XS : Mode::XL) : (s ? Mode::YS : Mode::YL);
            }
            case Operand::Ptr:
            case Operand::PtrIdx: {
                if (extended ? op.ptrSize == 'w' : op.ptrSize == 'e') {
                    bad("'" + op.text + "': this instruction needs a ." + std::string(extended ? "e" : "w") + " pointer");
                }
                if (extended) return op.kind == Operand::Ptr ? Mode::PE : op.reg == "x" ? Mode::PEX : Mode::PEY;
                bool s = shortSyntax(op.expr, eval(op.expr));
                if (op.kind == Operand::Ptr) return s ? Mode::PS : Mode::PL;
                if (op.reg == "x") return s ? Mode::PSX : Mode::PLX;
                return s ? Mode::PSY : Mode::PLY;
            }
            case Operand::Reg: break;
        }
        bad("'" + op.text + "' isn't a memory operand");
    }

    // The memory/immediate field of `op` in mode `m`.
    void emitField(Mode m, const Operand &op, int immBytes) {
        if (op.kind == Operand::Idx && op.expr.empty()) return;
        Val v = eval(op.expr);
        int n = m == Mode::Imm ? immBytes : fieldBytes(m);
        bool isAddress = m != Mode::Imm;
        if (n == 1) {
            emitByte(v, isAddress, op.text);
        } else if (n == 2) {
            field16(v, isAddress, op.text);
        } else if (n == 3) {
            field24(v, op.text);
        }
    }

    // Encodes `op` against `table`; false if the instruction has no such addressing mode.
    bool encodeMem(const Table &table, const Operand &op, int immBytes, bool extended = false) {
        if (op.kind == Operand::Reg) return false;
        Mode m = memMode(op, extended);
        const std::vector<uint8_t> *code = find(table, m);
        while (!code && widen(m)) code = find(table, m);
        if (!code) return false;
        emitBytes(*code);
        emitField(m, op, immBytes);
        return true;
    }

    [[noreturn]] void badMode(const std::string &mnemonic, const std::vector<Operand> &ops) {
        std::string text = mnemonic;
        for (size_t i = 0; i < ops.size(); i++) text += (i ? "," : " ") + ops[i].text;
        bad("'" + text + "': " + mnemonic + " has no such addressing mode");
    }

    void requireCount(const std::string &mnemonic, const std::vector<Operand> &ops, size_t n) {
        if (ops.size() != n) {
            bad("'" + mnemonic + "' needs " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", got " +
                std::to_string(ops.size()));
        }
    }

    static bool isReg(const Operand &op, const char *r) { return op.kind == Operand::Reg && op.reg == r; }

    // Signed displacement from the end of the instruction to `target`; the field is its last byte.
    void rel8(const Operand &target, int64_t instrLen) {
        if (target.kind != Operand::Dir) bad("'" + target.text + "' isn't a branch target");
        Val v = eval(target.expr);
        int64_t disp = 0;
        if (stage_ == 2) {
            if (v.rel == Rel::Ext) bad("relative branch target '" + target.text + "' must be defined in this file");
            if (v.rel == Rel::Data) bad("'" + target.text + "' is a RAM address, not code");
            if (objectMode_ && v.rel == Rel::Abs && namesSymbol(target.expr) == false) {
                bad("relative branch target '" + target.text + "' must be a label in an object file");
            }
            disp = v.v - (instrStart_ + instrLen);
            if (disp < -128 || disp > 127) {
                bad("branch target '" + target.text + "' is " + std::to_string(disp) +
                    " bytes away, outside the -128..127 range of a relative branch");
            }
        }
        emit8(static_cast<uint8_t>(disp & 0xFF));
    }

    uint8_t bitPos(const Operand &op) {
        if (op.kind != Operand::Imm) bad("bit number '" + op.text + "' must be an immediate #0..#7");
        Val v = eval(op.expr);
        if (v.rel != Rel::Abs || v.v < 0 || v.v > 7) bad("bit number '" + op.text + "' is out of range #0..#7");
        return static_cast<uint8_t>(v.v);
    }

    // BSET/BRES/BCPL/BCCM/BTJT/BTJF's byte address: always the long (16-bit) form.
    void bitAddress(const Operand &op) {
        if (op.kind != Operand::Dir) bad("'" + op.text + "': bit instructions only take a direct address");
        field16(eval(op.expr), true, op.text);
    }

    void encode(const std::string &mn, const std::vector<Operand> &ops) {
        if (auto it = inherentOps().find(mn); it != inherentOps().end()) {
            requireCount(mn, ops, 0);
            emitBytes(it->second);
            return;
        }
        if (auto it = relJumps().find(mn); it != relJumps().end()) {
            requireCount(mn, ops, 1);
            emitBytes(it->second);
            rel8(ops[0], static_cast<int64_t>(it->second.size()) + 1);
            return;
        }
        if (auto it = aluNibbles().find(mn); it != aluNibbles().end()) {
            requireCount(mn, ops, 2);
            if (mn == "sub" && isReg(ops[0], "sp")) {
                if (ops[1].kind != Operand::Imm) badMode(mn, ops);
                emit8(0x52);
                emitByte(eval(ops[1].expr), true, ops[1].text);
                return;
            }
            if (!isReg(ops[0], "a")) badMode(mn, ops);
            uint8_t n = it->second;
            if (!encodeMem(aluTable(n, static_cast<uint8_t>(0x10 | n), true), ops[1], 1)) badMode(mn, ops);
            return;
        }
        if (auto it = rmwNibbles().find(mn); it != rmwNibbles().end()) {
            requireCount(mn, ops, 1);
            uint8_t n = it->second;
            if (isReg(ops[0], "a")) {
                emit8(static_cast<uint8_t>(0x40 | n));
                return;
            }
            if (ops[0].kind == Operand::Imm || !encodeMem(rmwTable(n), ops[0], 0)) badMode(mn, ops);
            return;
        }
        if (auto it = wordRegOps().find(mn); it != wordRegOps().end()) {
            requireCount(mn, ops, 1);
            if (isReg(ops[0], "y")) emit8(0x90);
            else if (!isReg(ops[0], "x")) badMode(mn, ops);
            emit8(it->second);
            return;
        }
        if (mn == "ld") return encodeLd(ops);
        if (mn == "ldw") return encodeLdw(ops);
        if (mn == "ldf") return encodeLdf(ops);
        if (mn == "cpw") return encodeCpw(ops);
        if (mn == "addw" || mn == "subw") return encodeAddSubw(mn, ops);
        if (mn == "mov") return encodeMov(ops);
        if (mn == "call" || mn == "jp") {
            requireCount(mn, ops, 1);
            if (!encodeMem(jumpTable(mn == "call" ? 0xD : 0xC), ops[0], 0)) badMode(mn, ops);
            return;
        }
        if (mn == "callf" || mn == "jpf" || mn == "int") {
            requireCount(mn, ops, 1);
            uint8_t op = mn == "callf" ? 0x8D : mn == "jpf" ? 0xAC : 0x82;
            Table t = {{Mode::Ext, {op}}};
            if (mn != "int") t.push_back({Mode::PE, {0x92, op}});
            if (!encodeMem(t, ops[0], 0, /*extended=*/true)) badMode(mn, ops);
            return;
        }
        if (mn == "push" || mn == "pop") {
            requireCount(mn, ops, 1);
            bool push = mn == "push";
            if (isReg(ops[0], "a")) return emit8(push ? 0x88 : 0x84);
            if (isReg(ops[0], "cc")) return emit8(push ? 0x8A : 0x86);
            Table t = {{Mode::Long, {static_cast<uint8_t>(push ? 0x3B : 0x32)}}};
            if (push) t.push_back({Mode::Imm, {0x4B}});
            if (!encodeMem(t, ops[0], 1)) badMode(mn, ops);
            return;
        }
        if (mn == "pushw" || mn == "popw") {
            requireCount(mn, ops, 1);
            if (isReg(ops[0], "y")) emit8(0x90);
            else if (!isReg(ops[0], "x")) badMode(mn, ops);
            emit8(mn == "pushw" ? 0x89 : 0x85);
            return;
        }
        if (mn == "mul" || mn == "div") {
            requireCount(mn, ops, 2);
            if (mn == "div" && isReg(ops[0], "x") && isReg(ops[1], "y")) return emit8(0x65);
            if (!isReg(ops[1], "a")) badMode(mn, ops);
            if (isReg(ops[0], "y")) emit8(0x90);
            else if (!isReg(ops[0], "x")) badMode(mn, ops);
            emit8(mn == "mul" ? 0x42 : 0x62);
            return;
        }
        if (mn == "divw") {
            requireCount(mn, ops, 2);
            if (!isReg(ops[0], "x") || !isReg(ops[1], "y")) badMode(mn, ops);
            emit8(0x65);
            return;
        }
        if (mn == "rlwa" || mn == "rrwa") {
            if (ops.size() != 1 && ops.size() != 2) requireCount(mn, ops, 1);
            if (ops.size() == 2 && !isReg(ops[1], "a")) badMode(mn, ops);
            if (isReg(ops[0], "y")) emit8(0x90);
            else if (!isReg(ops[0], "x")) badMode(mn, ops);
            emit8(mn == "rlwa" ? 0x02 : 0x01);
            return;
        }
        if (mn == "exg") {
            requireCount(mn, ops, 2);
            const Operand *other = isReg(ops[0], "a") ? &ops[1] : isReg(ops[1], "a") ? &ops[0] : nullptr;
            if (!other) badMode(mn, ops);
            if (isReg(*other, "xl")) return emit8(0x41);
            if (isReg(*other, "yl")) return emit8(0x61);
            if (!encodeMem({{Mode::Long, {0x31}}}, *other, 0) || other->kind != Operand::Dir) badMode(mn, ops);
            return;
        }
        if (mn == "exgw") {
            requireCount(mn, ops, 2);
            if (!((isReg(ops[0], "x") && isReg(ops[1], "y")) || (isReg(ops[0], "y") && isReg(ops[1], "x")))) {
                badMode(mn, ops);
            }
            emit8(0x51);
            return;
        }
        if (mn == "bset" || mn == "bres" || mn == "bcpl" || mn == "bccm") {
            requireCount(mn, ops, 2);
            uint8_t pos = bitPos(ops[1]);
            bool odd = mn == "bres" || mn == "bccm";
            emit8(mn == "bset" || mn == "bres" ? 0x72 : 0x90);
            emit8(static_cast<uint8_t>(0x10 | (2 * pos + (odd ? 1 : 0))));
            bitAddress(ops[0]);
            return;
        }
        if (mn == "btjt" || mn == "btjf") {
            requireCount(mn, ops, 3);
            uint8_t pos = bitPos(ops[1]);
            emit8(0x72);
            emit8(static_cast<uint8_t>(2 * pos + (mn == "btjf" ? 1 : 0)));
            bitAddress(ops[0]);
            rel8(ops[2], 5);
            return;
        }
        bad("unknown instruction '" + mn + "'");
    }

    void encodeLd(const std::vector<Operand> &ops) {
        requireCount("ld", ops, 2);
        const Operand &d = ops[0], &s = ops[1];
        static const std::map<std::pair<std::string, std::string>, std::vector<uint8_t>> regPairs = {
            {{"xl", "a"}, {0x97}}, {{"a", "xl"}, {0x9F}}, {{"yl", "a"}, {0x90, 0x97}}, {{"a", "yl"}, {0x90, 0x9F}},
            {{"xh", "a"}, {0x95}}, {{"a", "xh"}, {0x9E}}, {{"yh", "a"}, {0x90, 0x95}}, {{"a", "yh"}, {0x90, 0x9E}},
        };
        if (d.kind == Operand::Reg && s.kind == Operand::Reg) {
            auto it = regPairs.find({d.reg, s.reg});
            if (it == regPairs.end()) badMode("ld", ops);
            emitBytes(it->second);
            return;
        }
        if (isReg(d, "a")) {
            if (!encodeMem(aluTable(0x6, 0x7B, true), s, 1)) badMode("ld", ops);
            return;
        }
        if (isReg(s, "a")) {
            if (d.kind == Operand::Imm || !encodeMem(aluTable(0x7, 0x6B, false), d, 0)) badMode("ld", ops);
            return;
        }
        badMode("ld", ops);
    }

    void encodeLdw(const std::vector<Operand> &ops) {
        requireCount("ldw", ops, 2);
        const Operand &d = ops[0], &s = ops[1];
        static const std::map<std::pair<std::string, std::string>, std::vector<uint8_t>> regPairs = {
            {{"y", "x"}, {0x90, 0x93}}, {{"x", "y"}, {0x93}},       {{"x", "sp"}, {0x96}},
            {{"sp", "x"}, {0x94}},      {{"y", "sp"}, {0x90, 0x96}}, {{"sp", "y"}, {0x90, 0x94}},
        };
        if (d.kind == Operand::Reg && s.kind == Operand::Reg) {
            auto it = regPairs.find({d.reg, s.reg});
            if (it == regPairs.end()) badMode("ldw", ops);
            emitBytes(it->second);
            return;
        }
        static const Table loadX = {
            {Mode::Imm, {0xAE}}, {Mode::Short, {0xBE}}, {Mode::Long, {0xCE}}, {Mode::X0, {0xFE}},
            {Mode::XS, {0xEE}},  {Mode::XL, {0xDE}},    {Mode::SP, {0x1E}},   {Mode::PS, {0x92, 0xCE}},
            {Mode::PL, {0x72, 0xCE}}, {Mode::PSX, {0x92, 0xDE}}, {Mode::PLX, {0x72, 0xDE}},
        };
        static const Table loadY = {
            {Mode::Imm, {0x90, 0xAE}}, {Mode::Short, {0x90, 0xBE}}, {Mode::Long, {0x90, 0xCE}},
            {Mode::Y0, {0x90, 0xFE}},  {Mode::YS, {0x90, 0xEE}},    {Mode::YL, {0x90, 0xDE}},
            {Mode::SP, {0x16}},        {Mode::PS, {0x91, 0xCE}},    {Mode::PSY, {0x91, 0xDE}},
        };
        static const Table storeX = {
            {Mode::Short, {0xBF}}, {Mode::Long, {0xCF}}, {Mode::SP, {0x1F}}, {Mode::PS, {0x92, 0xCF}},
            {Mode::PL, {0x72, 0xCF}}, {Mode::Y0, {0x90, 0xFF}}, {Mode::YS, {0x90, 0xEF}}, {Mode::YL, {0x90, 0xDF}},
            {Mode::PSY, {0x91, 0xDF}},
        };
        static const Table storeY = {
            {Mode::Short, {0x90, 0xBF}}, {Mode::Long, {0x90, 0xCF}}, {Mode::SP, {0x17}}, {Mode::PS, {0x91, 0xCF}},
            {Mode::X0, {0xFF}}, {Mode::XS, {0xEF}}, {Mode::XL, {0xDF}}, {Mode::PSX, {0x92, 0xDF}},
            {Mode::PLX, {0x72, 0xDF}},
        };
        bool ok = false;
        if (isReg(d, "x")) ok = encodeMem(loadX, s, 2);
        else if (isReg(d, "y")) ok = encodeMem(loadY, s, 2);
        else if (isReg(s, "x") && d.kind != Operand::Imm) ok = encodeMem(storeX, d, 0);
        else if (isReg(s, "y") && d.kind != Operand::Imm) ok = encodeMem(storeY, d, 0);
        if (!ok) badMode("ldw", ops);
    }

    void encodeLdf(const std::vector<Operand> &ops) {
        requireCount("ldf", ops, 2);
        const Operand &d = ops[0], &s = ops[1];
        static const Table load = {
            {Mode::Ext, {0xBC}}, {Mode::XE, {0xAF}}, {Mode::YE, {0x90, 0xAF}},
            {Mode::PEX, {0x92, 0xAF}}, {Mode::PEY, {0x91, 0xAF}}, {Mode::PE, {0x92, 0xBC}},
        };
        static const Table store = {
            {Mode::Ext, {0xBD}}, {Mode::XE, {0xA7}}, {Mode::YE, {0x90, 0xA7}},
            {Mode::PEX, {0x92, 0xA7}}, {Mode::PEY, {0x91, 0xA7}}, {Mode::PE, {0x92, 0xBD}},
        };
        bool ok = false;
        if (isReg(d, "a") && s.kind != Operand::Imm) ok = encodeMem(load, s, 0, true);
        else if (isReg(s, "a") && d.kind != Operand::Imm) ok = encodeMem(store, d, 0, true);
        if (!ok) badMode("ldf", ops);
    }

    void encodeCpw(const std::vector<Operand> &ops) {
        requireCount("cpw", ops, 2);
        static const Table cpX = {
            {Mode::Imm, {0xA3}}, {Mode::Short, {0xB3}}, {Mode::Long, {0xC3}}, {Mode::Y0, {0x90, 0xF3}},
            {Mode::YS, {0x90, 0xE3}}, {Mode::YL, {0x90, 0xD3}}, {Mode::SP, {0x13}}, {Mode::PS, {0x92, 0xC3}},
            {Mode::PL, {0x72, 0xC3}}, {Mode::PSY, {0x91, 0xD3}},
        };
        static const Table cpY = {
            {Mode::Imm, {0x90, 0xA3}}, {Mode::Short, {0x90, 0xB3}}, {Mode::Long, {0x90, 0xC3}}, {Mode::X0, {0xF3}},
            {Mode::XS, {0xE3}}, {Mode::XL, {0xD3}}, {Mode::PS, {0x91, 0xC3}}, {Mode::PSX, {0x92, 0xD3}},
            {Mode::PLX, {0x72, 0xD3}},
        };
        bool ok = false;
        if (isReg(ops[0], "x")) ok = encodeMem(cpX, ops[1], 2);
        else if (isReg(ops[0], "y")) ok = encodeMem(cpY, ops[1], 2);
        if (!ok) badMode("cpw", ops);
    }

    void encodeAddSubw(const std::string &mn, const std::vector<Operand> &ops) {
        requireCount(mn, ops, 2);
        bool add = mn == "addw";
        if (add && isReg(ops[0], "sp")) {
            if (ops[1].kind != Operand::Imm) badMode(mn, ops);
            emit8(0x5B);
            emitByte(eval(ops[1].expr), true, ops[1].text);
            return;
        }
        Table t;
        if (isReg(ops[0], "x")) {
            t = {{Mode::Imm, {static_cast<uint8_t>(add ? 0x1C : 0x1D)}},
                 {Mode::Long, {0x72, static_cast<uint8_t>(add ? 0xBB : 0xB0)}},
                 {Mode::SP, {0x72, static_cast<uint8_t>(add ? 0xFB : 0xF0)}}};
        } else if (isReg(ops[0], "y")) {
            t = {{Mode::Imm, {0x72, static_cast<uint8_t>(add ? 0xA9 : 0xA2)}},
                 {Mode::Long, {0x72, static_cast<uint8_t>(add ? 0xB9 : 0xB2)}},
                 {Mode::SP, {0x72, static_cast<uint8_t>(add ? 0xF9 : 0xF2)}}};
        } else {
            badMode(mn, ops);
        }
        if (!encodeMem(t, ops[1], 2)) badMode(mn, ops);
    }

    // MOV dst,src: the source field comes first in the encoding.
    void encodeMov(const std::vector<Operand> &ops) {
        requireCount("mov", ops, 2);
        const Operand &d = ops[0], &s = ops[1];
        if (d.kind != Operand::Dir) badMode("mov", ops);
        Val dv = eval(d.expr);
        if (s.kind == Operand::Imm) {
            emit8(0x35);
            emitByte(eval(s.expr), false, s.text);
            field16(dv, true, d.text);
            return;
        }
        if (s.kind != Operand::Dir) badMode("mov", ops);
        Val sv = eval(s.expr);
        if (shortSyntax(d.expr, dv) && shortSyntax(s.expr, sv)) {
            emit8(0x45);
            emitByte(sv, true, s.text);
            emitByte(dv, true, d.text);
            return;
        }
        emit8(0x55);
        field16(sv, true, s.text);
        field16(dv, true, d.text);
    }

    bool objectMode_;
    int stage_ = 1;
    std::vector<uint8_t> bytes_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::unordered_map<std::string, Sym> syms_;
    std::unordered_set<std::string> defined_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    bool orgSeen_ = false;
    int64_t instrStart_ = 0;
    std::unordered_map<std::string, uint32_t> dataLabels_;
    uint32_t dataCursor_ = 0;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kSTM8CoffMachine;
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

std::string assembleSTM8(const std::string &asmText) {
    Assembler assembler(/*objectMode=*/false);
    assembler.run(parseProgram(asmText));
    const auto &bytes = assembler.bytes();
    if (assembler.orgBase() + bytes.size() > kSTM8FlashEnd) {
        fail("the program needs flash up to " + hexStr(assembler.orgBase() + bytes.size()) +
             ", past the " + hexStr(kSTM8FlashEnd) + " limit of 16-bit CALL/JP addressing");
    }
    if (kSTM8RamBase + assembler.dataSize() > kSTM8RamDataLimit) {
        fail("globals need " + std::to_string(assembler.dataSize()) + " bytes of RAM, more than the " +
             std::to_string(kSTM8RamDataLimit - kSTM8RamBase) + " bytes below the frame stack");
    }
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleSTM8DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    Assembler assembler(allowExternal);
    assembler.run(parseProgram(asmText));
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleSTM8Object(const std::string &asmText) {
    Assembler assembler(/*objectMode=*/true);
    assembler.run(parseProgram(asmText));
    return buildObjectFile(assembler);
}

void patchSTM8Abs24(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t field = static_cast<uint32_t>(image[siteOffset]) << 16 | static_cast<uint32_t>(image[siteOffset + 1]) << 8 |
                     image[siteOffset + 2];
    field = (field + value) & 0xFFFFFF;
    image[siteOffset] = static_cast<uint8_t>(field >> 16);
    image[siteOffset + 1] = static_cast<uint8_t>((field >> 8) & 0xFF);
    image[siteOffset + 2] = static_cast<uint8_t>(field & 0xFF);
}

}  // namespace rcc
