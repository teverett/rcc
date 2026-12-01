#include "M16cAssembler.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"

namespace rcc {

namespace {

// `msg` without the "M16cAssembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("M16cAssembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ----------------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

std::vector<Syllable> exprToSyllables(RccAsmParser::ExprContext *ctx) {
    std::vector<Syllable> result;
    for (auto *syl : ctx->syllable()) {
        char sign = 0;
        if (auto *s = syl->sign()) sign = s->PLUS() ? '+' : '-';
        auto *atom = syl->atom();
        if (atom->expr() != nullptr) {
            Syllable g;
            g.sign = sign;
            g.kind = SylKind::Group;
            g.group = exprToSyllables(atom->expr());
            result.push_back(std::move(g));
        } else if (atom->NUMBER()) {
            result.push_back({sign, SylKind::Number, atom->NUMBER()->getText(), {}});
        } else {
            result.push_back({sign, SylKind::Symbol, atom->IDENT()->getText(), {}});
        }
    }
    if (result.empty()) fail("empty expression");
    return result;
}

bool allNumbers(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Symbol) return false;
        if (s.kind == SylKind::Group && !allNumbers(s.group)) return false;
    }
    return true;
}

// Every register name the dialect knows, so a bare identifier spelled like one is never taken as
// a label.
bool isRegisterName(const std::string &n) {
    static const std::set<std::string> names = {"r0",   "r1",   "r2",    "r3",    "r0l", "r0h", "r1l",
                                                "r1h",  "a0",   "a1",    "r2r0",  "r3r1", "a1a0", "sb",
                                                "fb",   "sp",   "intbl", "intbh", "flg", "isp", "pc"};
    return names.count(n) > 0;
}

// One operand. `Reg` is a bare register name; `Imm` a bare all-number expression; `Abs` a bare
// symbolic expression or a bracketed one with no base register (an absolute address); `Ind` is
// `[a0]`/`[a1]`/`[a1a0]`; `Rel` is `[base+disp]` with base a0/a1/sb/fb/sp.
struct Operand {
    enum Kind { Reg, Imm, Abs, Ind, Rel } kind = Imm;
    std::string reg;
    std::vector<Syllable> expr;
    std::string text;
};

Operand buildOperand(RccAsmParser::OperandContext *ctx, antlr4::ANTLRInputStream &input) {
    Operand op;
    op.text = input.getText(antlr4::misc::Interval(ctx->getStart()->getStartIndex(), ctx->getStop()->getStopIndex()));
    if (ctx->LBRACKET()) {
        if (ctx->size) fail("a size word before a bracketed operand isn't part of this target's dialect - the size "
                            "comes from the mnemonic's .b/.w suffix");
        std::vector<Syllable> syls = exprToSyllables(ctx->expr());
        std::vector<Syllable> rest;
        for (const auto &s : syls) {
            if (s.kind == SylKind::Symbol && isRegisterName(toLower(s.text))) {
                std::string r = toLower(s.text);
                if (r != "a0" && r != "a1" && r != "sb" && r != "fb" && r != "sp" && r != "a1a0") {
                    fail("'" + s.text + "' can't be a base register - only a0, a1, sb, fb or sp can");
                }
                if (!op.reg.empty()) fail("only one base register is allowed in '" + op.text + "'");
                if (s.sign == '-') fail("a base register can't be subtracted in '" + op.text + "'");
                op.reg = r;
                continue;
            }
            rest.push_back(s);
        }
        if (op.reg.empty()) {
            op.kind = Operand::Abs;
            op.expr = std::move(rest);
            return op;
        }
        if (rest.empty()) {
            if (op.reg == "a0" || op.reg == "a1" || op.reg == "a1a0") {
                op.kind = Operand::Ind;
                return op;
            }
            rest.push_back({0, SylKind::Number, "0", {}});
        }
        if (op.reg == "a1a0") fail("[a1a0] takes no displacement");
        op.kind = Operand::Rel;
        op.expr = std::move(rest);
        return op;
    }
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol &&
        isRegisterName(toLower(syls[0].text))) {
        op.kind = Operand::Reg;
        op.reg = toLower(syls[0].text);
        return op;
    }
    op.kind = allNumbers(syls) ? Operand::Imm : Operand::Abs;
    op.expr = std::move(syls);
    return op;
}

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, Dw, Db, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::vector<std::vector<Syllable>> exprList;
    std::string mnemonic;
    std::vector<Operand> operands;
    int srcLine = 0;   // C source line inside an asm block, else 0
    std::string text;  // the statement's own text, for error messages
};

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    if (srcLine <= 0) return text.empty() ? msg : msg + " in '" + text + "'";
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + (text.empty() ? "" : " in '" + text + "'");
}

// Maps each physical line of the assembly text to its C source line: `__asmline N` makes the
// following lines N, N+1, ...; `__asmline 0` ends the mapping.
std::vector<int> sourceLineMap(const std::string &text) {
    std::vector<int> map{0};
    std::istringstream in(text);
    std::string raw;
    int mapped = 0;
    while (std::getline(in, raw)) {
        size_t b = raw.find_first_not_of(" \t");
        if (b != std::string::npos && raw.compare(b, 9, "__asmline") == 0) {
            map.push_back(0);
            mapped = std::atoi(raw.c_str() + b + 9);
            continue;
        }
        map.push_back(mapped);
        if (mapped > 0) mapped++;
    }
    map.push_back(0);
    return map;
}

class ThrowingErrorListener : public antlr4::BaseErrorListener {
   public:
    explicit ThrowingErrorListener(const std::vector<int> &srcLines) : srcLines_(srcLines) {}
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t line, size_t col, const std::string &msg,
                     std::exception_ptr) override {
        int src = line < srcLines_.size() ? srcLines_[line] : 0;
        if (src > 0) fail(withSourceLine(src, "", "syntax error: " + msg));
        fail(std::to_string(line) + ":" + std::to_string(col) + ": " + msg);
    }

   private:
    const std::vector<int> &srcLines_;
};

// The base mnemonics the instruction encoder knows, used to recognise a `mnemonic:format`
// specifier, which the shared grammar lexes as a label followed by a one-letter mnemonic.
const std::set<std::string> &knownBases() {
    static const std::set<std::string> s = {
        "abs",   "adc",   "adcf",  "add",   "adjnz", "and",   "band",  "bclr",  "bnand", "bnor",  "bnot",
        "bntst", "bnxor", "bor",   "brk",   "bset",  "btst",  "btstc", "btsts", "bxor",  "cmp",   "dadc",
        "dadd",  "dec",   "div",   "divu",  "divx",  "dsbb",  "dsub",  "enter", "exitd", "exts",  "fclr",
        "fset",  "inc",   "int",   "into",  "jmp",   "jmpi",  "jmps",  "jsr",   "jsri",  "jsrs",  "ldc",
        "ldctx", "lde",   "ldintb", "ldipl", "mov",  "mova",  "movll", "movhl", "movlh", "movhh", "mul",
        "mulu",  "neg",   "nop",   "not",   "or",    "pop",   "popc",  "popm",  "push",  "pusha", "pushc",
        "pushm", "reit",  "rmpa",  "rolc",  "rorc",  "rot",   "rts",   "sbb",   "sbjnz", "sha",   "shl",
        "smovb", "smovf", "sstr",  "stc",   "stctx", "ste",   "stnz",  "stz",   "stzx",  "sub",   "tst",
        "und",   "wait",  "xchg",  "xor"};
    return s;
}

std::string baseOf(const std::string &m) {
    std::string b = m.substr(0, m.find_first_of(".:"));
    return b;
}

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    line.text = input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(), stmt->getStop()->getStopIndex()));
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) fail("'='-style equates aren't part of this target's dialect");
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) fail("'times' isn't part of this target's dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    // `mov.w:g ...` arrives as the label "mov.w" plus the mnemonic "g".
    if (mnemonic.size() == 1 && std::isalpha(static_cast<unsigned char>(mnemonic[0])) && !line.labels.empty() &&
        knownBases().count(baseOf(toLower(line.labels.back())))) {
        std::string prefix = toLower(line.labels.back());
        line.labels.pop_back();
        line.text = prefix + ":" + line.text;
        mnemonic = prefix + ":" + mnemonic;
    }
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) fail("'org' needs one plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db") {
        line.kind = mnemonic == "dw" ? Line::Dw : Line::Db;
        if (instr->operand().empty()) fail("'" + mnemonic + "' needs at least one value");
        for (auto *op : instr->operand()) {
            if (op->LBRACKET()) fail("'" + mnemonic + "' operand can't be bracketed");
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
        return line;
    }
    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address, N)
    // for the debug map.
    if (mnemonic == "__line") {
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) {
            fail("__line takes exactly one bare non-negative number");
        }
        std::vector<Syllable> syls = exprToSyllables(instr->operand(0)->expr());
        if (syls.size() != 1 || syls[0].kind != SylKind::Number || syls[0].sign != 0) {
            fail("__line takes exactly one bare non-negative number");
        }
        line.kind = Line::DebugLine;
        line.debugLine = std::stoi(syls[0].text);
        return line;
    }
    line.kind = Line::Instr;
    line.mnemonic = mnemonic;
    for (auto *op : instr->operand()) line.operands.push_back(buildOperand(op, input));
    return line;
}

std::vector<Line> parseProgram(const std::string &text) {
    std::vector<int> srcLines = sourceLineMap(text);

    antlr4::ANTLRInputStream input(text);
    RccAsmLexer lexer(&input);
    ThrowingErrorListener errors(srcLines);
    lexer.removeErrorListeners();
    lexer.addErrorListener(&errors);

    antlr4::CommonTokenStream tokens(&lexer);
    RccAsmParser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&errors);

    RccAsmParser::ProgramContext *prog = parser.program();

    std::vector<Line> lines;
    for (auto *lineCtx : prog->line()) {
        size_t phys = lineCtx->getStart()->getLine();
        int srcLine = phys < srcLines.size() ? srcLines[phys] : 0;
        auto *stmt = lineCtx->statement();
        if (stmt != nullptr) {
            auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
            if (instr && toLower(instr->mnemonic->getText()) == "__asmline") continue;
        }
        Line line;
        try {
            line = buildLine(lineCtx, input);
        } catch (const AsmError &e) {
            std::string t = stmt ? input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(),
                                                                         stmt->getStop()->getStopIndex()))
                                 : std::string();
            fail(withSourceLine(srcLine, t, e.msg));
        }
        line.srcLine = srcLine;
        lines.push_back(std::move(line));
    }
    return lines;
}

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t type;
};

// A mnemonic split into its base, `.size` suffix ('b', 'w', 'l', 's', 'a' or 0) and `:format`
// specifier ('g', 'q', 's', 'z' or 0).
struct Mnemonic {
    std::string base;
    char size = 0;
    char fmt = 0;
    std::string full;
};

Mnemonic splitMnemonic(const std::string &m) {
    Mnemonic r;
    r.full = m;
    std::string rest = m;
    size_t colon = rest.find(':');
    if (colon != std::string::npos) {
        std::string f = rest.substr(colon + 1);
        if (f.size() != 1 || std::string("gqsz").find(f[0]) == std::string::npos) {
            fail("unknown format specifier ':" + f + "' (the formats are :g, :q, :s and :z)");
        }
        r.fmt = f[0];
        rest = rest.substr(0, colon);
    }
    size_t dot = rest.find('.');
    if (dot != std::string::npos) {
        std::string s = rest.substr(dot + 1);
        if (s.size() != 1 || std::string("bwlsa").find(s[0]) == std::string::npos) {
            fail("unknown size specifier '." + s + "' on '" + m + "'");
        }
        r.size = s[0];
        rest = rest.substr(0, dot);
    }
    r.base = rest;
    return r;
}

// Condition codes: the 4-bit field Jcnd/BMcnd C use, by name.
const std::map<std::string, int> &conditions() {
    static const std::map<std::string, int> c = {
        {"geu", 0}, {"c", 0},  {"gtu", 1}, {"eq", 2}, {"z", 2},  {"n", 3},  {"ltu", 4}, {"nc", 4},
        {"leu", 5}, {"ne", 6}, {"nz", 6},  {"pz", 7}, {"le", 8}, {"o", 9},  {"ge", 10}, {"gt", 12},
        {"no", 13}, {"lt", 14}};
    return c;
}

// BMcnd dest's 8-bit condition byte.
int bmcndByte(int cond) {
    static const int map[16] = {0x00, 0x01, 0x02, 0x03, 0xF8, 0xF9, 0xFA, 0xFB,
                                0x04, 0x05, 0x06, -1,   0xFC, 0xFD, 0xFE, -1};
    return map[cond & 15];
}

int controlRegister(const std::string &r) {
    static const std::map<std::string, int> m = {{"intbl", 1}, {"intbh", 2}, {"flg", 3}, {"isp", 4},
                                                 {"sp", 5},    {"sb", 6},    {"fb", 7}};
    auto it = m.find(r);
    return it == m.end() ? -1 : it->second;
}

// --- Assembly ----------------------------------------------------------------

class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    // Jump sizes depend on label distances, so passes repeat until every label settles; a jump
    // only ever grows between passes, which guarantees that this terminates. The last pass
    // reports errors and records relocations.
    void run(const std::vector<Line> &lines) {
        jumpForm_.assign(lines.size(), 0);
        for (int i = 0; i < 64; i++) {
            auto before = labels_;
            grew_ = false;
            passNo_ = i;
            pass(lines, /*final=*/false);
            if (i > 0 && labels_ == before && !grew_) break;
        }
        passNo_ = 64;
        pass(lines, /*final=*/true);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    const std::map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines, bool final) {
        final_ = final;
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        std::set<std::string> seen;
        for (size_t i = 0; i < lines.size(); i++) {
            const Line &line = lines[i];
            lineIndex_ = i;
            try {
                for (const auto &lbl : line.labels) {
                    if (!seen.insert(lbl).second) fail("label '" + lbl + "' is defined more than once");
                    labels_[lbl] = here();
                }
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    uint32_t here() const { return orgBase_ + offset_; }

    void processLine(const Line &line) {
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Org: {
                Val v = eval(line.exprList.at(0));
                if (v.symbolic) fail("'org' needs a plain number");
                orgBase_ = static_cast<uint32_t>(v.v) - offset_;
                return;
            }
            case Line::Dw:
                for (const auto &e : line.exprList) emitField(Field{2, eval(e)}, "'dw' value", -32768, 65535);
                return;
            case Line::Db:
                for (const auto &e : line.exprList) {
                    Val v = eval(e);
                    if (v.symbolic) fail("'db' value must be a plain number");
                    emit8(static_cast<uint8_t>(checkRange(v.v, -128, 255, "'db' value")));
                }
                return;
            case Line::Instr:
                encode(splitMnemonic(line.mnemonic), line.operands);
                return;
            case Line::DebugLine:
                if (final_) debugLines_.push_back({here(), line.debugLine});
                return;
        }
    }

    // --- values -------------------------------------------------------------

    // An evaluated expression. `localCount` counts same-file labels (+1 added, -1 subtracted): 1
    // means the value moves with this object's linked base, 0 that it doesn't. `ext` names the
    // one external symbol it adds, if any.
    struct Val {
        int64_t v = 0;
        bool symbolic = false;
        int localCount = 0;
        std::string ext;
        bool unresolved = false;
    };

    static Val num(int64_t v) {
        Val r;
        r.v = v;
        return r;
    }

    Val eval(const std::vector<Syllable> &syls) {
        Val r;
        for (const auto &s : syls) {
            Val p;
            if (s.kind == SylKind::Group) {
                p = eval(s.group);
            } else if (s.kind == SylKind::Number) {
                const std::string &t = s.text;
                try {
                    if (t.size() > 2 && (t[1] == 'x' || t[1] == 'X')) {
                        p.v = static_cast<int64_t>(std::stoull(t.substr(2), nullptr, 16));
                    } else {
                        p.v = static_cast<int64_t>(std::stoull(t));
                    }
                } catch (const std::exception &) {
                    fail("number '" + t + "' is too large");
                }
                if (p.v > 0xFFFFFFFFLL) fail("number '" + t + "' is too large");
            } else {
                p.symbolic = true;
                auto it = labels_.find(s.text);
                if (it != labels_.end()) {
                    p.v = it->second;
                    p.localCount = 1;
                } else if (allowExternal_ && passNo_ > 0) {
                    // Every label is known after the first pass, so this one is in another object.
                    p.ext = s.text;
                } else if (!final_) {
                    p.unresolved = true;
                } else {
                    fail("undefined symbol '" + s.text + "'");
                }
            }
            if (s.sign == '-') {
                if (!p.ext.empty()) fail("an external symbol ('" + p.ext + "') can't be subtracted");
                r.v -= p.v;
                r.localCount -= p.localCount;
            } else {
                r.v += p.v;
                r.localCount += p.localCount;
                if (!p.ext.empty()) {
                    if (!r.ext.empty()) fail("an expression can name only one external symbol");
                    r.ext = p.ext;
                }
            }
            r.symbolic = r.symbolic || p.symbolic;
            r.unresolved = r.unresolved || p.unresolved;
        }
        if (final_ && (r.localCount < 0 || r.localCount > 1)) {
            fail("an expression can't add or subtract two labels' addresses");
        }
        return r;
    }

    int64_t checkRange(int64_t v, int64_t lo, int64_t hi, const std::string &what) {
        if (v < lo || v > hi) {
            fail(what + " " + std::to_string(v) + " is out of range (" + std::to_string(lo) + ".." +
                 std::to_string(hi) + ")");
        }
        return v;
    }

    // An extension field: `bytes` little-endian bytes holding `val`.
    struct Field {
        int bytes;
        Val val;
    };

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }

    // Emits `f`; a field computed from a label also records the relocation(s) a linker needs in
    // object mode. Range errors wait for the last pass, where every label has its final value.
    void emitField(const Field &f, const std::string &what, int64_t lo, int64_t hi) {
        int64_t v = f.val.v;
        if (final_) {
            if (f.val.symbolic && allowExternal_) {
                uint16_t type = f.bytes == 3 ? kM16cRelocAbs24 : kM16cRelocAbs16;
                if (f.bytes == 1) fail(what + " can't be a link-time address");
                if (f.val.localCount == 1) relocations_.push_back({offset_, "..", type});
                if (!f.val.ext.empty()) relocations_.push_back({offset_, f.val.ext, type});
            } else {
                checkRange(v, lo, hi, what);
            }
        }
        for (int i = 0; i < f.bytes; i++) emit8(static_cast<uint8_t>((static_cast<uint64_t>(v) >> (8 * i)) & 0xFF));
    }

    void emitFields(const std::vector<Field> &fs, const std::string &what) {
        for (const auto &f : fs) {
            int64_t hi = f.bytes == 1 ? 255 : f.bytes == 2 ? 65535 : 0xFFFFF;
            int64_t lo = f.bytes == 1 ? -128 : f.bytes == 2 ? -32768 : 0;
            emitField(f, what, lo, hi);
        }
    }

    // --- operands -------------------------------------------------------------

    std::string opText(const Operand &op) const { return "'" + op.text + "'"; }

    // A general (4-bit srcdest) operand: its code and extension fields. `size` is 'b' or 'w';
    // `dsp20` selects JMPI/JSRI.A's 20-bit dsp:20[A0]/[A1] in place of dsp:16.
    struct Gen {
        int code = 0;
        std::vector<Field> ext;
    };

    Gen general(const Operand &op, char size, bool dsp20 = false) {
        Gen g;
        switch (op.kind) {
            case Operand::Reg: {
                static const std::map<std::string, int> word = {{"r0", 0}, {"r1", 1}, {"r2", 2}, {"r3", 3},
                                                                {"a0", 4}, {"a1", 5}};
                static const std::map<std::string, int> byte = {{"r0l", 0}, {"r0h", 1}, {"r1l", 2}, {"r1h", 3},
                                                                {"a0", 4},  {"a1", 5}};
                const auto &table = size == 'b' ? byte : word;
                auto it = table.find(op.reg);
                if (it == table.end()) {
                    if (size == 'b' && word.count(op.reg)) {
                        fail("'" + op.reg + "' is a 16-bit register; a .b operand needs r0l, r0h, r1l, r1h, a0 or a1");
                    }
                    if (size == 'w' && byte.count(op.reg)) {
                        fail("'" + op.reg + "' is an 8-bit register; a .w operand needs r0-r3, a0 or a1");
                    }
                    fail("register '" + op.reg + "' can't be used here");
                }
                g.code = it->second;
                return g;
            }
            case Operand::Imm:
                fail("an immediate (" + opText(op) + ") can't be used here");
            case Operand::Ind:
                if (op.reg == "a1a0") fail("[a1a0] is only valid for lde/ste");
                g.code = op.reg == "a0" ? 6 : 7;
                return g;
            case Operand::Abs: {
                g.code = 15;
                g.ext.push_back({2, eval(op.expr)});
                return g;
            }
            case Operand::Rel: {
                Val v = eval(op.expr);
                if (op.reg == "sp") fail("[sp+n] can only be used by mov");
                if (op.reg == "fb") {
                    if (v.symbolic) fail("an fb displacement must be a plain number");
                    checkRange(v.v, -128, 127, "fb displacement");
                    g.code = 11;
                    g.ext.push_back({1, v});
                    return g;
                }
                int base8 = op.reg == "a0" ? 8 : op.reg == "a1" ? 9 : 10;
                if (!v.symbolic) checkRange(v.v, 0, dsp20 && op.reg != "sb" ? 0xFFFFF : 65535, op.reg + " displacement");
                if (!v.symbolic && v.v <= 255) {
                    g.code = base8;
                    g.ext.push_back({1, v});
                } else {
                    g.code = base8 + 4;
                    g.ext.push_back({dsp20 && op.reg != "sb" ? 3 : 2, v});
                }
                return g;
            }
        }
        fail("internal: unhandled operand kind");
    }

    // The 3-bit dest field the :S formats use: R0H, R0L, dsp:8[SB], dsp:8[FB], abs16 (byte
    // operands only).
    std::optional<Gen> dest3(const Operand &op) {
        Gen g;
        if (op.kind == Operand::Reg && op.reg == "r0h") return Gen{3, {}};
        if (op.kind == Operand::Reg && op.reg == "r0l") return Gen{4, {}};
        if (op.kind == Operand::Abs) return Gen{7, {{2, eval(op.expr)}}};
        if (op.kind == Operand::Rel && (op.reg == "sb" || op.reg == "fb")) {
            Val v = eval(op.expr);
            if (v.symbolic) return std::nullopt;
            if (op.reg == "sb" && v.v >= 0 && v.v <= 255) return Gen{5, {{1, v}}};
            if (op.reg == "fb" && v.v >= -128 && v.v <= 127) return Gen{6, {{1, v}}};
        }
        return std::nullopt;
    }

    // The 2-bit src field of the :S formats: dsp:8[SB], dsp:8[FB], abs16, or (00) the register
    // `other` names.
    std::optional<Gen> src2(const Operand &op, const std::string &other) {
        if (op.kind == Operand::Reg && op.reg == other) return Gen{0, {}};
        std::optional<Gen> d = dest3(op);
        if (!d || d->code < 5) return std::nullopt;
        return Gen{d->code - 4, d->ext};
    }

    bool isReg(const Operand &op, const std::string &r) const { return op.kind == Operand::Reg && op.reg == r; }

    int64_t immValue(const Operand &op, const std::string &what) {
        if (op.kind != Operand::Imm) fail(what + " must be a number, not " + opText(op));
        return eval(op.expr).v;
    }

    void needCount(const Mnemonic &m, const std::vector<Operand> &ops, size_t n) {
        if (ops.size() != n) {
            fail("'" + m.full + "' needs " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", not " +
                 std::to_string(ops.size()));
        }
    }

    char needSize(const Mnemonic &m, const std::string &allowed = "bw") {
        if (m.size == 0) fail("'" + m.full + "' needs a size suffix (" + sizeList(allowed) + ")");
        if (allowed.find(m.size) == std::string::npos) {
            fail("'" + m.full + "': ." + std::string(1, m.size) + " isn't a valid size here (" + sizeList(allowed) + ")");
        }
        return m.size;
    }
    static std::string sizeList(const std::string &allowed) {
        std::string s;
        for (char c : allowed) s += (s.empty() ? "." : "/.") + std::string(1, c);
        return s;
    }
    void noSize(const Mnemonic &m) {
        if (m.size != 0) fail("'" + m.full + "' takes no size suffix");
    }
    void allowFormats(const Mnemonic &m, const std::string &formats) {
        if (m.fmt != 0 && formats.find(m.fmt) == std::string::npos) {
            fail("'" + m.full + "': :" + std::string(1, m.fmt) + " isn't a format of '" + m.base + "'");
        }
    }

    Field immField(const Operand &op, char size, const std::string &what) {
        Val v = eval(op.expr);
        if (op.kind != Operand::Imm) fail(what + " must be a number, not " + opText(op));
        if (size == 'b') checkRange(v.v, -128, 255, what);
        else checkRange(v.v, -32768, 65535, what);
        return {size == 'b' ? 1 : 2, v};
    }

    // --- jumps ----------------------------------------------------------------

    Val target(const Operand &op, const std::string &what) {
        if (op.kind != Operand::Abs && op.kind != Operand::Imm) fail(what + " must be a label or address, not " + opText(op));
        return eval(op.expr);
    }

    // Distance from `base` to a jump target; an external or (before the last pass) unknown target
    // counts as unreachable by any relative form.
    std::optional<int64_t> distance(const Val &t, uint32_t base) {
        if (!t.ext.empty() || t.unresolved) return std::nullopt;
        if (allowExternal_ && t.localCount != 1 && t.symbolic) return std::nullopt;
        if (allowExternal_ && !t.symbolic) return std::nullopt;
        return t.v - static_cast<int64_t>(base);
    }

    // Records that this line's sizeless jump needs at least `size` bytes; a size never shrinks.
    void growJump(int size) {
        int &cur = jumpForm_[lineIndex_];
        if (cur == 0) {
            cur = size;
            return;
        }
        if (size > cur) {
            if (final_) fail("internal: jump size changed in the last pass");
            grew_ = true;
            cur = size;
        }
    }

    void relative(const Val &t, uint32_t base, int bytes, const std::string &what) {
        auto d = distance(t, base);
        if (!d) {
            if (!final_) {
                for (int i = 0; i < bytes; i++) emit8(0);
                return;
            }
            fail(what + ": target isn't defined in this file, so it can't be reached by a relative jump");
        }
        int64_t lim = bytes == 1 ? 128 : 32768;
        if (final_) checkRange(*d, -lim, lim - 1, what + " displacement");
        for (int i = 0; i < bytes; i++) emit8(static_cast<uint8_t>((static_cast<uint64_t>(*d) >> (8 * i)) & 0xFF));
    }

    void absolute24(const Val &t, const std::string &what) {
        Field f{3, t};
        emitField(f, what, 0, 0xFFFFF);
    }

    // jmp: .s/.b/.w/.a, or with no size the smallest that reaches.
    void encodeJmp(const Mnemonic &m, const std::vector<Operand> &ops) {
        needCount(m, ops, 1);
        if (m.fmt) fail("'" + m.full + "': jmp takes a .s/.b/.w/.a size, not a format specifier");
        Val t = target(ops[0], "jmp target");
        uint32_t at = here();
        char form = m.size;
        if (form == 0) {
            // The instruction's size in bytes: 1 = .s, 2 = .b, 3 = .w, 4 = .a.
            auto d = distance(t, at);
            int need;
            if (!d) need = (t.unresolved && !final_) ? 1 : 4;
            else if (*d >= 2 && *d <= 9) need = 1;
            else if (*d - 1 >= -128 && *d - 1 <= 127) need = 2;
            else if (*d - 1 >= -32768 && *d - 1 <= 32767) need = 3;
            else need = 4;
            growJump(need);
            form = "sbwa"[jumpForm_[lineIndex_] - 1];
        }
        switch (form) {
            case 's': {
                auto d = distance(t, at);
                if (!d) {
                    if (final_) fail("jmp.s: target isn't defined in this file, so it can't be reached by a relative jump");
                    emit8(0x60);
                    return;
                }
                if (final_) checkRange(*d, 2, 9, "jmp.s distance");
                emit8(static_cast<uint8_t>(0x60 | ((*d - 2) & 7)));
                return;
            }
            case 'b':
                emit8(0xFE);
                relative(t, at + 1, 1, "jmp.b");
                return;
            case 'w':
                emit8(0xF4);
                relative(t, at + 1, 2, "jmp.w");
                return;
            case 'a':
                emit8(0xFC);
                absolute24(t, "jmp.a target");
                return;
            default:
                fail("'" + m.full + "': jmp's size must be .s, .b, .w or .a");
        }
    }

    void encodeJsr(const Mnemonic &m, const std::vector<Operand> &ops) {
        needCount(m, ops, 1);
        if (m.fmt) fail("'" + m.full + "': jsr takes a .w/.a size, not a format specifier");
        Val t = target(ops[0], "jsr target");
        uint32_t at = here();
        char form = m.size;
        if (form == 0) {
            auto d = distance(t, at);
            bool near = d ? (*d - 1 >= -32768 && *d - 1 <= 32767) : (t.unresolved && !final_);
            growJump(near ? 3 : 4);
            form = jumpForm_[lineIndex_] == 3 ? 'w' : 'a';
        }
        if (form == 'w') {
            emit8(0xF5);
            relative(t, at + 1, 2, "jsr.w");
        } else if (form == 'a') {
            emit8(0xFD);
            absolute24(t, "jsr.a target");
        } else {
            fail("'" + m.full + "': jsr's size must be .w or .a");
        }
    }

    // --- the instruction set ----------------------------------------------------

    void encode(const Mnemonic &m, const std::vector<Operand> &ops) {
        const std::string &b = m.base;

        if (b == "jmp") return encodeJmp(m, ops);
        if (b == "jsr") return encodeJsr(m, ops);

        // Jcnd label.
        if (b.size() > 1 && b[0] == 'j' && conditions().count(b.substr(1))) {
            noSize(m);
            needCount(m, ops, 1);
            int cnd = conditions().at(b.substr(1));
            Val t = target(ops[0], "'" + b + "' target");
            uint32_t at = here();
            if (cnd < 8) {
                emit8(static_cast<uint8_t>(0x68 | cnd));
                relative(t, at + 1, 1, "'" + b + "'");
            } else {
                emit8(0x7D);
                emit8(static_cast<uint8_t>(0xC0 | cnd));
                relative(t, at + 2, 1, "'" + b + "'");
            }
            return;
        }
        // BMcnd dest / BMcnd C.
        if (b.size() > 2 && b.compare(0, 2, "bm") == 0 && conditions().count(b.substr(2))) {
            noSize(m);
            int cnd = conditions().at(b.substr(2));
            if (ops.size() == 1 && ops[0].kind == Operand::Abs && ops[0].expr.size() == 1 &&
                toLower(ops[0].expr[0].text) == "c" && ops[0].expr[0].kind == SylKind::Symbol) {
                emit8(0x7D);
                emit8(static_cast<uint8_t>(0xD0 | cnd));
                return;
            }
            Gen g = bitOperand(m, ops);
            emit8(0x7E);
            emit8(static_cast<uint8_t>(0x20 | g.code));
            emitFields(g.ext, "bit address");
            emit8(static_cast<uint8_t>(bmcndByte(cnd)));
            return;
        }

        static const std::map<std::string, uint8_t> implied = {
            {"brk", 0x00}, {"nop", 0x04}, {"rts", 0xF3}, {"into", 0xF6}, {"reit", 0xFB}, {"und", 0xFF}};
        if (auto it = implied.find(b); it != implied.end()) {
            noSize(m);
            needCount(m, ops, 0);
            emit8(it->second);
            return;
        }
        static const std::map<std::string, uint16_t> implied2 = {
            {"exitd", 0x7DF2}, {"wait", 0x7DF3}};
        if (auto it = implied2.find(b); it != implied2.end()) {
            noSize(m);
            needCount(m, ops, 0);
            emit8(static_cast<uint8_t>(it->second >> 8));
            emit8(static_cast<uint8_t>(it->second & 0xFF));
            return;
        }
        // String/multiply-accumulate: .b/.w, no operands.
        static const std::map<std::string, uint8_t> string = {
            {"smovf", 0xE8}, {"smovb", 0xE9}, {"sstr", 0xEA}, {"rmpa", 0xF1}};
        if (auto it = string.find(b); it != string.end()) {
            char sz = needSize(m);
            needCount(m, ops, 0);
            emit8(sz == 'w' ? 0x7D : 0x7C);
            emit8(it->second);
            return;
        }

        if (b == "mov") return encodeMov(m, ops);
        static const std::set<std::string> alu = {"add", "sub", "and", "or", "xor", "cmp", "tst", "adc", "sbb"};
        if (alu.count(b)) return encodeAlu(m, ops);

        // One-operand G-format group: 0111 01?w xxxx dest.
        static const std::map<std::string, uint16_t> unary = {
            {"neg", 0x7450}, {"rolc", 0x76A0}, {"rorc", 0x76B0}, {"adcf", 0x76E0}, {"abs", 0x76F0}};
        if (auto it = unary.find(b); it != unary.end()) {
            char sz = needSize(m);
            needCount(m, ops, 1);
            allowFormats(m, "");
            Gen g = writable(ops[0], sz);
            emit8(static_cast<uint8_t>((it->second >> 8) | (sz == 'w' ? 1 : 0)));
            emit8(static_cast<uint8_t>((it->second & 0xF0) | g.code));
            emitFields(g.ext, "operand");
            return;
        }
        if (b == "not") {
            char sz = needSize(m);
            needCount(m, ops, 1);
            allowFormats(m, "gs");
            std::optional<Gen> s = sz == 'b' ? dest3(ops[0]) : std::nullopt;
            if (m.fmt == 's' && !s) fail("'" + m.full + "' needs r0l, r0h, [sb+n], [fb+n] or an absolute address");
            if (s && m.fmt != 'g') {
                emit8(static_cast<uint8_t>(0xB8 | s->code));
                emitFields(s->ext, "operand");
                return;
            }
            Gen g = writable(ops[0], sz);
            emit8(sz == 'w' ? 0x75 : 0x74);
            emit8(static_cast<uint8_t>(0x70 | g.code));
            emitFields(g.ext, "operand");
            return;
        }
        if (b == "inc" || b == "dec") {
            char sz = needSize(m);
            needCount(m, ops, 1);
            allowFormats(m, "");
            if (sz == 'w') {
                if (!isReg(ops[0], "a0") && !isReg(ops[0], "a1")) fail("'" + m.full + "' only takes a0 or a1");
                int d = isReg(ops[0], "a1") ? 8 : 0;
                emit8(static_cast<uint8_t>((b == "inc" ? 0xB2 : 0xF2) | d));
                return;
            }
            std::optional<Gen> s = dest3(ops[0]);
            if (!s) fail("'" + m.full + "' needs r0l, r0h, [sb+n], [fb+n] or an absolute address, not " + opText(ops[0]));
            emit8(static_cast<uint8_t>((b == "inc" ? 0xA0 : 0xA8) | s->code));
            emitFields(s->ext, "operand");
            return;
        }
        if (b == "exts") {
            char sz = needSize(m);
            needCount(m, ops, 1);
            if (sz == 'w') {
                if (!isReg(ops[0], "r0")) fail("'exts.w' only takes r0");
                emit8(0x7C);
                emit8(0xF3);
                return;
            }
            Gen g = writable(ops[0], 'b');
            if (g.code == 1 || g.code == 3 || g.code == 4 || g.code == 5) {
                fail("'exts.b' takes r0l, r1l or a memory operand, not " + opText(ops[0]));
            }
            emit8(0x7C);
            emit8(static_cast<uint8_t>(0x60 | g.code));
            emitFields(g.ext, "operand");
            return;
        }
        if (b == "mul" || b == "mulu") {
            char sz = needSize(m);
            needCount(m, ops, 2);
            allowFormats(m, "g");
            Gen d = writable(ops[1], sz);
            static const std::set<int> badB = {1, 3, 5}, badW = {2, 3, 5};
            if ((sz == 'b' ? badB : badW).count(d.code)) {
                fail("'" + m.full + "': the product is twice as wide as " + opText(ops[1]) + " and has no register "
                     "to go in - use " + (sz == 'b' ? "r0l, r1l" : "r0, r1") + ", a0 or memory");
            }
            if (ops[0].kind == Operand::Imm) {
                emit8(sz == 'w' ? 0x7D : 0x7C);
                emit8(static_cast<uint8_t>((b == "mul" ? 0x50 : 0x40) | d.code));
                emitFields(d.ext, "operand");
                emitFields({immField(ops[0], sz, "immediate")}, "immediate");
                return;
            }
            Gen s = general(ops[0], sz);
            emit8(static_cast<uint8_t>((b == "mul" ? 0x78 : 0x70) | (sz == 'w' ? 1 : 0)));
            emit8(static_cast<uint8_t>((s.code << 4) | d.code));
            emitFields(s.ext, "operand");
            emitFields(d.ext, "operand");
            return;
        }
        if (b == "div" || b == "divu" || b == "divx") {
            char sz = needSize(m);
            needCount(m, ops, 1);
            int sub = b == "div" ? 0xD : b == "divu" ? 0xC : 0x9;
            int immSub = b == "div" ? 0xE1 : b == "divu" ? 0xE0 : 0xE3;
            if (ops[0].kind == Operand::Imm) {
                emit8(sz == 'w' ? 0x7D : 0x7C);
                emit8(static_cast<uint8_t>(immSub));
                emitFields({immField(ops[0], sz, "divisor")}, "divisor");
                return;
            }
            Gen s = general(ops[0], sz);
            emit8(sz == 'w' ? 0x77 : 0x76);
            emit8(static_cast<uint8_t>((sub << 4) | s.code));
            emitFields(s.ext, "operand");
            return;
        }
        if (b == "dadd" || b == "dsub" || b == "dadc" || b == "dsbb") {
            char sz = needSize(m);
            needCount(m, ops, 2);
            int k = b == "dadd" ? 0 : b == "dsub" ? 1 : b == "dadc" ? 2 : 3;
            if (!isReg(ops[1], sz == 'w' ? "r0" : "r0l")) fail("'" + m.full + "''s destination must be " + (sz == 'w' ? "r0" : "r0l"));
            emit8(sz == 'w' ? 0x7D : 0x7C);
            if (ops[0].kind == Operand::Imm) {
                emit8(static_cast<uint8_t>(0xEC | k));
                emitFields({immField(ops[0], sz, "immediate")}, "immediate");
                return;
            }
            if (!isReg(ops[0], sz == 'w' ? "r1" : "r0h")) fail("'" + m.full + "''s source must be an immediate or " + (sz == 'w' ? "r1" : "r0h"));
            emit8(static_cast<uint8_t>(0xE4 | k));
            return;
        }
        if (b == "rot" || b == "shl" || b == "sha") return encodeShift(m, ops);

        if (b == "push" || b == "pop") return encodePushPop(m, ops);
        if (b == "pushm" || b == "popm") {
            noSize(m);
            if (ops.empty()) fail("'" + b + "' needs at least one register");
            static const char *pushOrder[8] = {"fb", "sb", "a1", "a0", "r3", "r2", "r1", "r0"};
            static const char *popOrder[8] = {"r0", "r1", "r2", "r3", "a0", "a1", "sb", "fb"};
            const char *const *order = b == "pushm" ? pushOrder : popOrder;
            int mask = 0;
            for (const auto &op : ops) {
                int bit = -1;
                for (int i = 0; i < 8; i++) {
                    if (op.kind == Operand::Reg && op.reg == order[i]) bit = i;
                }
                if (bit < 0) fail("'" + b + "' takes r0-r3, a0, a1, sb and fb, not " + opText(op));
                if (mask & (1 << bit)) fail("'" + b + "' lists " + opText(op) + " twice");
                mask |= 1 << bit;
            }
            emit8(b == "pushm" ? 0xEC : 0xED);
            emit8(static_cast<uint8_t>(mask));
            return;
        }
        if (b == "pushc" || b == "popc") {
            noSize(m);
            needCount(m, ops, 1);
            int cr = ops[0].kind == Operand::Reg ? controlRegister(ops[0].reg) : -1;
            if (cr < 0) fail("'" + b + "' needs a control register (intbl, intbh, flg, isp, sp, sb, fb), not " + opText(ops[0]));
            emit8(0xEB);
            emit8(static_cast<uint8_t>((cr << 4) | (b == "pushc" ? 2 : 3)));
            return;
        }
        if (b == "pusha" || b == "mova") {
            noSize(m);
            needCount(m, ops, b == "mova" ? 2 : 1);
            Gen s = general(ops[0], 'w');
            if (s.code < 8) fail("'" + b + "' needs a memory operand with an address ([a0+n], [a1+n], [sb+n], [fb+n] or absolute), not " + opText(ops[0]));
            if (b == "pusha") {
                emit8(0x7D);
                emit8(static_cast<uint8_t>(0x90 | s.code));
                emitFields(s.ext, "operand");
                return;
            }
            static const std::map<std::string, int> dst = {{"r0", 0}, {"r1", 1}, {"r2", 2}, {"r3", 3}, {"a0", 4}, {"a1", 5}};
            auto it = ops[1].kind == Operand::Reg ? dst.find(ops[1].reg) : dst.end();
            if (it == dst.end()) fail("'mova''s destination must be r0-r3, a0 or a1, not " + opText(ops[1]));
            emit8(0xEB);
            emit8(static_cast<uint8_t>((it->second << 4) | 0x08 | (s.code - 8)));
            emitFields(s.ext, "operand");
            return;
        }
        if (b == "ldc") {
            noSize(m);
            needCount(m, ops, 2);
            int cr = ops[1].kind == Operand::Reg ? controlRegister(ops[1].reg) : -1;
            if (cr < 0) fail("'ldc' needs a control register destination (intbl, intbh, flg, isp, sp, sb, fb), not " + opText(ops[1]));
            if (ops[0].kind == Operand::Imm) {
                emit8(0xEB);
                emit8(static_cast<uint8_t>(cr << 4));
                emitFields({immField(ops[0], 'w', "immediate")}, "immediate");
                return;
            }
            Gen s = general(ops[0], 'w');
            emit8(0x7A);
            emit8(static_cast<uint8_t>(0x80 | (cr << 4) | s.code));
            emitFields(s.ext, "operand");
            return;
        }
        if (b == "stc") {
            noSize(m);
            needCount(m, ops, 2);
            if (isReg(ops[0], "pc")) {
                Gen d = writable(ops[1], 'w');
                emit8(0x7C);
                emit8(static_cast<uint8_t>(0xC0 | d.code));
                emitFields(d.ext, "operand");
                return;
            }
            int cr = ops[0].kind == Operand::Reg ? controlRegister(ops[0].reg) : -1;
            if (cr < 0) fail("'stc' needs a control register source (intbl, intbh, flg, isp, sp, sb, fb, pc), not " + opText(ops[0]));
            Gen d = writable(ops[1], 'w');
            emit8(0x7B);
            emit8(static_cast<uint8_t>(0x80 | (cr << 4) | d.code));
            emitFields(d.ext, "operand");
            return;
        }
        if (b == "ldintb") {
            noSize(m);
            needCount(m, ops, 1);
            int64_t v = immValue(ops[0], "'ldintb' operand");
            checkRange(v, 0, 0xFFFFF, "'ldintb' operand");
            emit8(0xEB);
            emit8(0x20);
            emit8(static_cast<uint8_t>((v >> 16) & 0x0F));
            emit8(0x00);
            emit8(0xEB);
            emit8(0x10);
            emit8(static_cast<uint8_t>(v & 0xFF));
            emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
            return;
        }
        if (b == "ldipl") {
            noSize(m);
            needCount(m, ops, 1);
            int64_t v = checkRange(immValue(ops[0], "'ldipl' level"), 0, 7, "'ldipl' level");
            emit8(0x7D);
            emit8(static_cast<uint8_t>(0xA0 | v));
            return;
        }
        if (b == "fset" || b == "fclr") {
            noSize(m);
            needCount(m, ops, 1);
            static const std::map<std::string, int> flags = {{"c", 0}, {"d", 1}, {"z", 2}, {"s", 3},
                                                             {"b", 4}, {"o", 5}, {"i", 6}, {"u", 7}};
            std::string name = ops[0].kind == Operand::Abs && ops[0].expr.size() == 1 ? toLower(ops[0].expr[0].text) : "";
            auto it = flags.find(name);
            if (it == flags.end()) fail("'" + b + "' needs a flag (c, d, z, s, b, o, i, u), not " + opText(ops[0]));
            emit8(0xEB);
            emit8(static_cast<uint8_t>((it->second << 4) | (b == "fset" ? 4 : 5)));
            return;
        }
        if (b == "int") {
            noSize(m);
            needCount(m, ops, 1);
            int64_t v = checkRange(immValue(ops[0], "'int' vector"), 0, 63, "'int' vector");
            emit8(0xEB);
            emit8(static_cast<uint8_t>(0xC0 | v));
            return;
        }
        if (b == "jmps" || b == "jsrs") {
            noSize(m);
            needCount(m, ops, 1);
            int64_t v = checkRange(immValue(ops[0], "special page number"), 18, 255, "special page number");
            emit8(b == "jmps" ? 0xEE : 0xEF);
            emit8(static_cast<uint8_t>(v));
            return;
        }
        if (b == "enter") {
            noSize(m);
            needCount(m, ops, 1);
            int64_t v = checkRange(immValue(ops[0], "'enter' frame size"), 0, 255, "'enter' frame size");
            emit8(0x7C);
            emit8(0xF2);
            emit8(static_cast<uint8_t>(v));
            return;
        }
        if (b == "ldctx" || b == "stctx") {
            noSize(m);
            needCount(m, ops, 2);
            if (ops[0].kind != Operand::Abs || ops[1].kind != Operand::Abs) {
                fail("'" + b + "' takes two absolute addresses (abs16, abs20)");
            }
            emit8(b == "ldctx" ? 0x7C : 0x7D);
            emit8(0xF0);
            emitField({2, eval(ops[0].expr)}, "abs16 address", 0, 65535);
            emitField({3, eval(ops[1].expr)}, "abs20 address", 0, 0xFFFFF);
            return;
        }
        if (b == "jmpi" || b == "jsri") {
            char sz = needSize(m, "wa");
            needCount(m, ops, 1);
            int sub = (b == "jmpi" ? 0 : 1) + (sz == 'w' ? 2 : 0);
            Gen s;
            if (sz == 'a' && ops[0].kind == Operand::Reg) {
                static const std::map<std::string, int> pairs = {{"r2r0", 0}, {"r3r1", 1}, {"a1a0", 4}};
                auto it = pairs.find(ops[0].reg);
                if (it == pairs.end()) fail("'" + m.full + "' needs a 20-bit register pair (r2r0, r3r1, a1a0), not " + opText(ops[0]));
                s.code = it->second;
            } else {
                s = general(ops[0], 'w', /*dsp20=*/true);
            }
            emit8(0x7D);
            emit8(static_cast<uint8_t>((sub << 4) | s.code));
            emitFields(s.ext, "operand");
            return;
        }
        if (b == "lde" || b == "ste") {
            char sz = needSize(m);
            needCount(m, ops, 2);
            const Operand &far = b == "lde" ? ops[0] : ops[1];
            const Operand &near = b == "lde" ? ops[1] : ops[0];
            Gen g = b == "lde" ? writable(near, sz) : general(near, sz);
            int sub;
            std::vector<Field> farExt;
            if (far.kind == Operand::Abs) {
                sub = 0;
                farExt.push_back({3, eval(far.expr)});
            } else if (far.kind == Operand::Rel && far.reg == "a0") {
                sub = 1;
                farExt.push_back({3, eval(far.expr)});
            } else if (far.kind == Operand::Ind && far.reg == "a1a0") {
                sub = 2;
            } else {
                fail("'" + m.full + "''s 20-bit address must be absolute, [a0+n] or [a1a0], not " + opText(far));
            }
            emit8(sz == 'w' ? 0x75 : 0x74);
            emit8(static_cast<uint8_t>(((b == "lde" ? 8 : 0) + sub) << 4 | g.code));
            emitFields(g.ext, "operand");
            for (const auto &f : farExt) emitField(f, "20-bit address", 0, 0xFFFFF);
            return;
        }
        if (b == "xchg") {
            char sz = needSize(m);
            needCount(m, ops, 2);
            Gen s = general(ops[0], sz);
            if (s.code > 3) fail("'" + m.full + "''s first operand must be " + (sz == 'b' ? "r0l, r0h, r1l or r1h" : "r0-r3") + ", not " + opText(ops[0]));
            Gen d = writable(ops[1], sz);
            emit8(sz == 'w' ? 0x7B : 0x7A);
            emit8(static_cast<uint8_t>((s.code << 4) | d.code));
            emitFields(d.ext, "operand");
            return;
        }
        if (b == "movll" || b == "movhl" || b == "movlh" || b == "movhh") {
            noSize(m);
            needCount(m, ops, 2);
            int hl = b == "movll" ? 0 : b == "movhl" ? 1 : b == "movlh" ? 2 : 3;
            bool toR0l = isReg(ops[1], "r0l");
            if (!toR0l && !isReg(ops[0], "r0l")) fail("'" + b + "' needs r0l as its source or destination");
            const Operand &other = toR0l ? ops[0] : ops[1];
            Gen g = toR0l ? general(other, 'b') : writable(other, 'b');
            if (g.code == 0 || g.code == 4 || g.code == 5) fail("'" + b + "''s other operand can't be " + opText(other));
            emit8(0x7C);
            emit8(static_cast<uint8_t>((toR0l ? 0x00 : 0x80) | (hl << 4) | g.code));
            emitFields(g.ext, "operand");
            return;
        }
        if (b == "stnz" || b == "stz" || b == "stzx") {
            noSize(m);
            allowFormats(m, "s");
            needCount(m, ops, b == "stzx" ? 3 : 2);
            const Operand &dst = ops.back();
            std::optional<Gen> d = dest3(dst);
            if (!d) fail("'" + b + "' needs r0l, r0h, [sb+n], [fb+n] or an absolute address, not " + opText(dst));
            emit8(static_cast<uint8_t>((b == "stnz" ? 0xD0 : b == "stz" ? 0xC8 : 0xD8) | d->code));
            emitFields({immField(ops[0], 'b', "immediate")}, "immediate");
            emitFields(d->ext, "operand");
            if (b == "stzx") emitFields({immField(ops[1], 'b', "immediate")}, "immediate");
            return;
        }
        if (b == "adjnz" || b == "sbjnz") {
            char sz = needSize(m);
            needCount(m, ops, 3);
            int64_t v = immValue(ops[0], "'" + b + "' step");
            if (b == "sbjnz") {
                checkRange(v, -7, 8, "'sbjnz' step");
                v = -v;
            } else {
                checkRange(v, -8, 7, "'adjnz' step");
            }
            uint32_t at = here();
            Gen d = writable(ops[1], sz);
            Val t = target(ops[2], "'" + b + "' target");
            emit8(sz == 'w' ? 0xF9 : 0xF8);
            emit8(static_cast<uint8_t>(((v & 0xF) << 4) | d.code));
            emitFields(d.ext, "operand");
            relative(t, at + 2, 1, "'" + b + "'");
            return;
        }
        static const std::map<std::string, int> bitOps = {
            {"btstc", 0x0}, {"btsts", 0x1}, {"bntst", 0x3}, {"band", 0x4}, {"bnand", 0x5}, {"bor", 0x6},
            {"bnor", 0x7},  {"bclr", 0x8},  {"bset", 0x9},  {"bnot", 0xA}, {"btst", 0xB},  {"bxor", 0xC},
            {"bnxor", 0xD}};
        if (auto it = bitOps.find(b); it != bitOps.end()) {
            noSize(m);
            static const std::map<std::string, int> shortForm = {{"bclr", 0x40}, {"bset", 0x48}, {"bnot", 0x50}, {"btst", 0x58}};
            auto sf = shortForm.find(b);
            allowFormats(m, sf != shortForm.end() ? "gs" : "");
            // bit,base:11[SB]: the byte offset (0-255) and a 3-bit bit number.
            if (sf != shortForm.end() && m.fmt != 'g' && ops.size() == 2 && ops[1].kind == Operand::Rel && ops[1].reg == "sb") {
                Val off = eval(ops[1].expr);
                int64_t bit = immValue(ops[0], "bit number");
                if (!off.symbolic && off.v >= 0 && off.v <= 255 && bit >= 0 && bit <= 7) {
                    emit8(static_cast<uint8_t>(sf->second | bit));
                    emit8(static_cast<uint8_t>(off.v));
                    return;
                }
            }
            if (m.fmt == 's') fail("'" + m.full + "' needs a bit 0-7 and [sb+n] with n 0-255");
            Gen g = bitOperand(m, ops);
            emit8(0x7E);
            emit8(static_cast<uint8_t>((it->second << 4) | g.code));
            emitFields(g.ext, "bit address");
            return;
        }
        if (knownBases().count(b)) fail("'" + m.full + "' isn't a valid form of '" + b + "'");
        fail("unknown instruction '" + m.full + "'");
    }

    // A general operand that is written: anything general() accepts, never an immediate.
    Gen writable(const Operand &op, char size) {
        if (op.kind == Operand::Imm) fail("an immediate (" + opText(op) + ") can't be a destination");
        return general(op, size);
    }

    // A bit operand: `bit,reg` (bit 0-15 of r0-r3/a0/a1), `[a0]`/`[a1]`/`[a0+n]`/`[a1+n]` (a bit
    // address relative to the address register), or `bit,[sb+n]`/`bit,[fb+n]`/`bit,abs` with a
    // byte offset/address and a bit 0-7.
    Gen bitOperand(const Mnemonic &m, const std::vector<Operand> &ops) {
        if (ops.size() == 1) {
            const Operand &op = ops[0];
            if (op.kind == Operand::Ind) return general(op, 'w');
            if (op.kind == Operand::Rel && (op.reg == "a0" || op.reg == "a1")) return general(op, 'w');
            fail("'" + m.full + "' needs 'bit,operand', or [a0]/[a1]/[a0+n]/[a1+n], not " + opText(op));
        }
        needCount(m, ops, 2);
        int64_t bit = immValue(ops[0], "bit number");
        const Operand &op = ops[1];
        if (op.kind == Operand::Reg) {
            checkRange(bit, 0, 15, "bit number");
            Gen g = general(op, 'w');
            g.ext.push_back({1, num(bit)});
            return g;
        }
        checkRange(bit, 0, 7, "bit number");
        if (op.kind == Operand::Abs) {
            Val v = eval(op.expr);
            if (v.symbolic) fail("a bit operand's address must be a plain number");
            checkRange(v.v, 0, 0x1FFF, "bit operand address");
            return Gen{15, {{2, num(v.v * 8 + bit)}}};
        }
        if (op.kind == Operand::Rel && (op.reg == "sb" || op.reg == "fb")) {
            Val v = eval(op.expr);
            if (v.symbolic) fail("a bit operand's displacement must be a plain number");
            int64_t addr = v.v * 8 + bit;
            if (op.reg == "fb") {
                checkRange(v.v, -16, 15, "fb bit-operand byte offset");
                return Gen{11, {{1, num(addr)}}};
            }
            checkRange(v.v, 0, 0x1FFF, "sb bit-operand byte offset");
            if (addr <= 255) return Gen{10, {{1, num(addr)}}};
            return Gen{14, {{2, num(addr)}}};
        }
        fail("'" + m.full + "' can't address a bit in " + opText(op));
    }

    void encodeMov(const Mnemonic &m, const std::vector<Operand> &ops) {
        char sz = needSize(m);
        needCount(m, ops, 2);
        allowFormats(m, "gqsz");
        const Operand &src = ops[0], &dst = ops[1];
        int w = sz == 'w' ? 1 : 0;
        if (src.kind == Operand::Imm) {
            int64_t v = eval(src.expr).v;
            bool aReg = isReg(dst, "a0") || isReg(dst, "a1");
            std::optional<Gen> d3 = sz == 'b' ? dest3(dst) : std::nullopt;
            if (dst.kind == Operand::Rel && dst.reg == "sp") fail("mov can't store an immediate to [sp+n]");
            char f = m.fmt;
            if (f == 0) {
                if (sz == 'b' && v == 0 && d3) f = 'z';
                else if (v >= -8 && v <= 7) f = 'q';
                else if (aReg || d3) f = 's';
                else f = 'g';
            }
            if (f == 'z') {
                if (sz != 'b' || !d3) fail("'" + m.full + "' needs .b and r0l, r0h, [sb+n], [fb+n] or an absolute address");
                if (v != 0) fail("'" + m.full + "' only stores 0");
                emit8(static_cast<uint8_t>(0xB0 | d3->code));
                emitFields(d3->ext, "operand");
                return;
            }
            if (f == 'q') {
                checkRange(v, -8, 7, "'" + m.full + "' immediate");
                Gen d = writable(dst, sz);
                emit8(static_cast<uint8_t>(0xD8 | w));
                emit8(static_cast<uint8_t>(((v & 0xF) << 4) | d.code));
                emitFields(d.ext, "operand");
                return;
            }
            if (f == 's') {
                if (aReg) {
                    emit8(static_cast<uint8_t>((sz == 'w' ? 0xA2 : 0xE2) | (isReg(dst, "a1") ? 8 : 0)));
                    emitFields({immField(src, sz, "immediate")}, "immediate");
                    return;
                }
                if (!d3) fail("'" + m.full + "' needs a0, a1, or (.b) r0l, r0h, [sb+n], [fb+n] or an absolute address");
                emit8(static_cast<uint8_t>(0xC0 | d3->code));
                emitFields({immField(src, sz, "immediate")}, "immediate");
                emitFields(d3->ext, "operand");
                return;
            }
            Gen d = writable(dst, sz);
            emit8(static_cast<uint8_t>(0x74 | w));
            emit8(static_cast<uint8_t>(0xC0 | d.code));
            emitFields(d.ext, "operand");
            emitFields({immField(src, sz, "immediate")}, "immediate");
            return;
        }
        // dsp:8[SP] forms.
        if ((src.kind == Operand::Rel && src.reg == "sp") || (dst.kind == Operand::Rel && dst.reg == "sp")) {
            if (m.fmt != 0 && m.fmt != 'g') fail("'" + m.full + "': [sp+n] only has the :g format");
            bool load = src.kind == Operand::Rel && src.reg == "sp";
            if (load && dst.kind == Operand::Rel && dst.reg == "sp") fail("mov can't copy [sp+n] to [sp+n]");
            const Operand &spOp = load ? src : dst;
            Val disp = eval(spOp.expr);
            if (disp.symbolic) fail("an sp displacement must be a plain number");
            checkRange(disp.v, -128, 127, "sp displacement");
            Gen g = load ? writable(dst, sz) : general(src, sz);
            emit8(static_cast<uint8_t>(0x74 | w));
            emit8(static_cast<uint8_t>((load ? 0xB0 : 0x30) | g.code));
            emitFields(g.ext, "operand");
            emit8(static_cast<uint8_t>(disp.v & 0xFF));
            return;
        }
        if (m.fmt == 'q' || m.fmt == 'z') fail("'" + m.full + "' needs an immediate source");
        if (sz == 'b' && m.fmt != 'g') {
            // src -> R0L/R0H.
            if (isReg(dst, "r0l") || isReg(dst, "r0h")) {
                int d = isReg(dst, "r0h") ? 1 : 0;
                if (auto s = src2(src, d ? "r0l" : "r0h")) {
                    emit8(static_cast<uint8_t>(0x08 | (d << 2) | s->code));
                    emitFields(s->ext, "operand");
                    return;
                }
            }
            // R0L/R0H -> dest.
            if (isReg(src, "r0l") || isReg(src, "r0h")) {
                std::optional<Gen> d = dest3(dst);
                if (d && d->code >= 5) {
                    emit8(static_cast<uint8_t>((isReg(src, "r0h") ? 0x04 : 0x00) | (d->code - 4)));
                    emitFields(d->ext, "operand");
                    return;
                }
            }
            // src -> A0/A1.
            if (isReg(dst, "a0") || isReg(dst, "a1")) {
                int d = isReg(dst, "a1") ? 1 : 0;
                if (auto s = src2(src, d ? "r0l" : "r0h")) {
                    emit8(static_cast<uint8_t>(0x30 | (d << 2) | s->code));
                    emitFields(s->ext, "operand");
                    return;
                }
            }
            if (m.fmt == 's') fail("'" + m.full + "': these operands have no :s format");
        }
        if (m.fmt == 's') fail("'" + m.full + "': these operands have no :s format");
        Gen s = general(src, sz);
        Gen d = writable(dst, sz);
        emit8(static_cast<uint8_t>(0x72 | w));
        emit8(static_cast<uint8_t>((s.code << 4) | d.code));
        emitFields(s.ext, "operand");
        emitFields(d.ext, "operand");
    }

    void encodeAlu(const Mnemonic &m, const std::vector<Operand> &ops) {
        struct Alu {
            uint8_t src;     // :G src,dest (w=0)
            int immSub;      // 0111 011w xxxx dest
            int quick;       // :Q #imm4 (w=0), or -1
            int shortImm;    // .B:S #imm8,dest3, or -1
            int shortSrc;    // .B:S src,R0L/R0H, or -1
        };
        static const std::map<std::string, Alu> table = {
            {"add", {0xA0, 0x4, 0xC8, 0x80, 0x20}}, {"sub", {0xA8, 0x5, -1, 0x88, 0x28}},
            {"and", {0x90, 0x2, -1, 0x90, 0x10}},   {"or", {0x98, 0x3, -1, 0x98, 0x18}},
            {"xor", {0x88, 0x1, -1, -1, -1}},       {"cmp", {0xC0, 0x8, 0xD0, 0xE0, 0x38}},
            {"tst", {0x80, 0x0, -1, -1, -1}},       {"adc", {0xB0, 0x6, -1, -1, -1}},
            {"sbb", {0xB8, 0x7, -1, -1, -1}}};
        const Alu &a = table.at(m.base);
        char sz = needSize(m);
        needCount(m, ops, 2);
        std::string formats = (m.base == "tst" || m.base == "adc" || m.base == "sbb") ? "" : "g";
        if (a.quick >= 0) formats += "q";
        if (a.shortImm >= 0) formats += "s";
        allowFormats(m, formats);
        const Operand &src = ops[0], &dst = ops[1];
        int w = sz == 'w' ? 1 : 0;

        if (m.base == "add" && isReg(dst, "sp")) {
            if (src.kind != Operand::Imm) fail("'" + m.full + "' can only add an immediate to sp");
            int64_t v = eval(src.expr).v;
            if (m.fmt == 's') fail("'" + m.full + "': add to sp has no :s format");
            if (m.fmt == 'q' || (m.fmt == 0 && v >= -8 && v <= 7)) {
                checkRange(v, -8, 7, "'" + m.full + "' immediate");
                emit8(0x7D);
                emit8(static_cast<uint8_t>(0xB0 | (v & 0xF)));
                return;
            }
            emit8(static_cast<uint8_t>(0x7C | w));
            emit8(0xEB);
            emitFields({immField(src, sz, "immediate")}, "immediate");
            return;
        }
        if (src.kind == Operand::Imm) {
            int64_t v = eval(src.expr).v;
            std::optional<Gen> d3 = (sz == 'b' && a.shortImm >= 0) ? dest3(dst) : std::nullopt;
            char f = m.fmt;
            if (f == 0) {
                if (a.quick >= 0 && v >= -8 && v <= 7) f = 'q';
                else if (d3) f = 's';
                else f = 'g';
            }
            if (f == 'q') {
                checkRange(v, -8, 7, "'" + m.full + "' immediate");
                Gen d = m.base == "cmp" ? general(dst, sz) : writable(dst, sz);
                emit8(static_cast<uint8_t>(a.quick | w));
                emit8(static_cast<uint8_t>(((v & 0xF) << 4) | d.code));
                emitFields(d.ext, "operand");
                return;
            }
            if (f == 's') {
                if (sz != 'b' || !d3) fail("'" + m.full + "' needs .b and r0l, r0h, [sb+n], [fb+n] or an absolute address");
                emit8(static_cast<uint8_t>(a.shortImm | d3->code));
                emitFields({immField(src, 'b', "immediate")}, "immediate");
                emitFields(d3->ext, "operand");
                return;
            }
            Gen d = writable(dst, sz);
            emit8(static_cast<uint8_t>(0x76 | w));
            emit8(static_cast<uint8_t>((a.immSub << 4) | d.code));
            emitFields(d.ext, "operand");
            emitFields({immField(src, sz, "immediate")}, "immediate");
            return;
        }
        if (m.fmt == 'q') fail("'" + m.full + "' needs an immediate source");
        if (a.shortSrc >= 0 && sz == 'b' && m.fmt != 'g' && (isReg(dst, "r0l") || isReg(dst, "r0h"))) {
            int d = isReg(dst, "r0h") ? 1 : 0;
            if (auto s = src2(src, d ? "r0l" : "r0h")) {
                emit8(static_cast<uint8_t>(a.shortSrc | (d << 2) | s->code));
                emitFields(s->ext, "operand");
                return;
            }
        }
        if (m.fmt == 's') fail("'" + m.full + "': these operands have no :s format");
        Gen s = general(src, sz);
        Gen d = writable(dst, sz);
        emit8(static_cast<uint8_t>(a.src | w));
        emit8(static_cast<uint8_t>((s.code << 4) | d.code));
        emitFields(s.ext, "operand");
        emitFields(d.ext, "operand");
    }

    void encodeShift(const Mnemonic &m, const std::vector<Operand> &ops) {
        const std::string &b = m.base;
        needCount(m, ops, 2);
        const Operand &cnt = ops[0], &dst = ops[1];
        if (m.size == 'l') {
            if (b == "rot") fail("'rot.l' doesn't exist - only shl.l and sha.l");
            int d = isReg(dst, "r2r0") ? 0 : isReg(dst, "r3r1") ? 1 : -1;
            if (d < 0) fail("'" + m.full + "' needs r2r0 or r3r1, not " + opText(dst));
            emit8(0xEB);
            if (isReg(cnt, "r1h")) {
                emit8(static_cast<uint8_t>((b == "shl" ? 0x01 : 0x21) | (d << 4)));
                return;
            }
            int64_t v = immValue(cnt, "shift count");
            emit8(static_cast<uint8_t>((b == "shl" ? 0x80 : 0xA0) | (d << 4) | shiftCount4(v)));
            return;
        }
        char sz = needSize(m, "bwl");
        allowFormats(m, "q");
        if (isReg(cnt, "r1h")) {
            if (m.fmt == 'q') fail("'" + m.full + "' needs an immediate count");
            Gen d = writable(dst, sz);
            if ((sz == 'b' && d.code == 3) || (sz == 'w' && d.code == 1)) {
                fail("'" + m.full + "': " + opText(dst) + " holds the shift count (r1h) and can't be shifted by it");
            }
            static const std::map<std::string, int> sub = {{"rot", 0x60}, {"shl", 0xE0}, {"sha", 0xF0}};
            emit8(sz == 'w' ? 0x75 : 0x74);
            emit8(static_cast<uint8_t>(sub.at(b) | d.code));
            emitFields(d.ext, "operand");
            return;
        }
        if (cnt.kind != Operand::Imm) fail("'" + m.full + "''s count must be a number (1-8 or -1..-8) or r1h, not " + opText(cnt));
        int64_t v = eval(cnt.expr).v;
        Gen d = writable(dst, sz);
        static const std::map<std::string, int> op = {{"rot", 0xE0}, {"shl", 0xE8}, {"sha", 0xF0}};
        emit8(static_cast<uint8_t>(op.at(b) | (sz == 'w' ? 1 : 0)));
        emit8(static_cast<uint8_t>((shiftCount4(v) << 4) | d.code));
        emitFields(d.ext, "operand");
    }

    // The 4-bit quick shift/rotate count: 1..8 as 0..7, -1..-8 as 8..15.
    int shiftCount4(int64_t v) {
        if (v == 0 || v < -8 || v > 8) fail("shift count " + std::to_string(v) + " is out of range (1..8 or -1..-8)");
        return v > 0 ? static_cast<int>(v - 1) : static_cast<int>(7 - v);
    }

    void encodePushPop(const Mnemonic &m, const std::vector<Operand> &ops) {
        bool push = m.base == "push";
        char sz = needSize(m);
        needCount(m, ops, 1);
        allowFormats(m, "gs");
        const Operand &op = ops[0];
        if (op.kind == Operand::Imm) {
            if (!push) fail("'" + m.full + "' can't pop into an immediate");
            if (m.fmt == 's') fail("'" + m.full + "': an immediate push has no :s format");
            emit8(sz == 'w' ? 0x7D : 0x7C);
            emit8(0xE2);
            emitFields({immField(op, sz, "immediate")}, "immediate");
            return;
        }
        if (m.fmt != 'g') {
            if (sz == 'b' && (isReg(op, "r0l") || isReg(op, "r0h"))) {
                emit8(static_cast<uint8_t>((push ? 0x82 : 0x92) | (isReg(op, "r0h") ? 8 : 0)));
                return;
            }
            if (sz == 'w' && (isReg(op, "a0") || isReg(op, "a1"))) {
                emit8(static_cast<uint8_t>((push ? 0xC2 : 0xD2) | (isReg(op, "a1") ? 8 : 0)));
                return;
            }
            if (m.fmt == 's') fail("'" + m.full + "' needs " + (sz == 'b' ? "r0l or r0h" : "a0 or a1"));
        }
        Gen g = push ? general(op, sz) : writable(op, sz);
        emit8(sz == 'w' ? 0x75 : 0x74);
        emit8(static_cast<uint8_t>((push ? 0x40 : 0xD0) | g.code));
        emitFields(g.ext, "operand");
    }

    std::vector<uint8_t> bytes_;
    std::map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::vector<int> jumpForm_;
    size_t lineIndex_ = 0;
    int passNo_ = 0;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    bool final_ = false;
    bool grew_ = false;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kM16cCoffMachine;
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.type});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.cpp's writeDebugMap()). `symbols` is the
// exact (label, isFunc) list the codegen's debugSymbols_ collects.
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

}  // namespace

std::string assembleM16c(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleM16cDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleM16cObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
