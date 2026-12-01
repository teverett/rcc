#include "SaturnAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"
#include "fileformat/coff/CoffFormat.h"

namespace rcc {

namespace {

// `msg` without the "SaturnAssembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("SaturnAssembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ---------------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// A bare register name (`a`/`c`/`b`/`d0`/`d1`) is Reg; anything else (a number, a label, or
// `label+N`) is Value - resolved as a 32-bit word (an address, when it names a label).
struct Operand {
    enum Kind { Reg, Value, Bracket } kind = Value;
    int reg = -1;                  // Reg
    std::vector<Syllable> expr;    // Value
    // Bracket ([Rb+disp] or [abs]): baseReg == -1 means no base register (an absolute address).
    int baseReg = -1;
    std::vector<Syllable> disp;    // may be empty (no displacement syllables -> 0)
};

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Saturn's own register letters (a/c/b) plus its address registers (d0/d1), used here as this
// backend's stack pointer (d0) and frame pointer (d1) - see SaturnCodegen.h.
int regNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = {
        {"a", 0}, {"c", 1}, {"b", 2}, {"d0", 3}, {"d1", 4},
    };
    auto it = names.find(lower);
    return it == names.end() ? -1 : it->second;
}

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

// A syllable that is exactly one unsigned register name.
int bareReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Symbol) return -1;
    return regNumber(toLower(s.text));
}

// Register names of the real HP Saturn that this backend doesn't model (the `d` working
// register, the `p` pointer, the r0-r4 scratch registers, status/hardware-status bits, the
// return stack and the I/O registers). They are reserved rather than treated as symbols, so
// real Saturn syntax such as `P=5` is an error instead of an equate.
bool isUnmodeledSaturnRegister(const std::string &lower) {
    static const std::unordered_set<std::string> names = {"d",  "p",  "st", "hst", "r0",   "r1", "r2",
                                                           "r3", "r4", "pc", "in",  "rstk", "out"};
    return names.count(lower) != 0;
}

// A register name is never a symbol, so one inside a value or displacement expression is a
// mistake (`mov a, c+4`), not a reference to a label called `c`.
void rejectRegisters(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Group) {
            rejectRegisters(s.group);
        } else if (s.kind == SylKind::Symbol && regNumber(toLower(s.text)) >= 0) {
            fail("register '" + s.text + "' can't be used inside an expression");
        } else if (s.kind == SylKind::Symbol && isUnmodeledSaturnRegister(toLower(s.text))) {
            fail("'" + s.text + "' is a real HP Saturn register this backend doesn't model (registers are a, b, c, d0, d1)");
        }
    }
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    Operand op;
    if (ctx->LBRACKET()) {
        op.kind = Operand::Bracket;
        std::vector<Syllable> syls = exprToSyllables(ctx->expr());
        // At most one syllable may name a register (base); every other syllable is the
        // displacement expression. No base register at all means an absolute address.
        std::vector<Syllable> disp;
        bool sawBase = false;
        for (const auto &s : syls) {
            int r = s.kind == SylKind::Symbol && s.sign != '-' ? regNumber(toLower(s.text)) : -1;
            if (r >= 0 && sawBase) fail("a memory operand takes at most one base register");
            if (r >= 0) {
                op.baseReg = r;
                sawBase = true;
            } else {
                disp.push_back(s);
            }
        }
        rejectRegisters(disp);
        op.disp = std::move(disp);
        return op;
    }
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    if (syls.size() == 1) {
        if (int r = bareReg(syls[0]); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
    }
    rejectRegisters(syls);
    op.kind = Operand::Value;
    op.expr = std::move(syls);
    return op;
}

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    if (srcLine <= 0) return msg;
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

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Dw, Dh, Db, Instr, DebugLine } kind = None;
    int debugLine = 0;  // DebugLine
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Dw/Dh/Db (N)
    std::string mnemonic;                           // Instr
    std::vector<Operand> operands;                  // Instr
    int srcLine = 0;                                // C source line inside an asm block, else 0
    std::string text;                               // the statement's own text, for error messages
};

void checkDefinable(const std::string &name) {
    std::string lower = toLower(name);
    if (regNumber(lower) >= 0 || isUnmodeledSaturnRegister(lower)) {
        fail("'" + name + "' is a register name and can't be defined as a symbol");
    }
}

// Plain-word mnemonics of the real HP Saturn instruction set (SASM reference, see
// tests/isa/saturn.txt) that this backend's dialect doesn't have, so their error can say why.
bool isRealSaturnOnly(const std::string &lower) {
    static const char *const names[] = {
        "abex",   "cdex",   "ar0ex",  "cr1ex",  "asl",    "asr",    "asrb",   "asrc",   "bsl",
        "bsrc",   "csr",    "dsrb",   "goc",    "gonc",   "gosub",  "gosubl", "govlng", "golong",
        "goyes",  "rtnyes", "rtncc",  "rtnsxm", "lchex",  "lcasc",  "clrhst", "clrst",  "config",
        "inton",  "intoff", "reset",  "sethex", "setdec", "shutdn",
    };
    for (const char *n : names) {
        if (lower == n) return true;
    }
    return false;
}

void requireOperands(RccAsmParser::InstrStmtContext *instr, const std::string &mnemonic, size_t min, size_t max) {
    size_t n = instr->operand().size();
    if (n >= min && n <= max) return;
    std::string want = min == max ? std::to_string(min) + (min == 1 ? " operand" : " operands") : "at least one operand";
    fail("'" + mnemonic + "' takes " + want + ", got " + std::to_string(n));
}

Line buildLine(RccAsmParser::LineContext *ctx) {
    Line line;
    for (auto *lbl : ctx->label()) {
        checkDefinable(lbl->IDENT()->getText());
        line.labels.push_back(lbl->IDENT()->getText());
    }

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        checkDefinable(line.equateName);
        line.exprList.push_back(exprToSyllables(assign->rhs));
        rejectRegisters(line.exprList.back());
        return line;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) fail("'times' isn't part of this target's dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        requireOperands(instr, mnemonic, 1, 1);
        if (instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        rejectRegisters(line.exprList.back());
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db" || mnemonic == "dh") {
        line.kind = mnemonic == "dw" ? Line::Dw : mnemonic == "dh" ? Line::Dh : Line::Db;
        requireOperands(instr, mnemonic, 1, SIZE_MAX);
        for (auto *op : instr->operand()) {
            if (op->LBRACKET()) fail("'" + mnemonic + "' operand can't be bracketed");
            line.exprList.push_back(exprToSyllables(op->expr()));
            rejectRegisters(line.exprList.back());
        }
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op - not a real instruction, so it's intercepted
    // here the same way "org" is. Emits no byte and doesn't advance `offset_`;
    // Assembler::processLine() just records (current address, N) into debugLines_ when it sees
    // one.
    if (mnemonic == "__line") {
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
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
    for (auto *op : instr->operand()) line.operands.push_back(buildOperand(op));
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
        antlr4::Token *last = stmt ? stmt->getStop() : lineCtx->label().empty() ? nullptr : lineCtx->label().back()->getStop();
        std::string t = last ? input.getText(antlr4::misc::Interval(lineCtx->getStart()->getStartIndex(),
                                                                     last->getStopIndex()))
                             : std::string();
        Line line;
        try {
            line = buildLine(lineCtx);
        } catch (const AsmError &e) {
            fail(withSourceLine(srcLine, t, e.msg));
        }
        line.srcLine = srcLine;
        line.text = t;
        lines.push_back(std::move(line));
    }
    return lines;
}

// A pending fixup, turned into an ObjRelocation once assembly is done.
struct Relocation {
    uint32_t offset;
    std::string symbolName;
};

// --- Opcode table ---------------------------------------------------------
// See SaturnAssembler.h's own header comment: this encoding is this backend's own invention, not
// real Saturn machine code. Every instruction's own size is fixed by its mnemonic plus its
// operands' syntactic shape (register vs. value), never by any symbol's resolved value, so a
// two-pass assembler's pass 1 (sizing) and pass 2 (resolving/emitting) always agree.
enum Opcode : uint8_t {
    OpHalt = 0x00,
    OpClr = 0x01,
    OpMov = 0x02,
    OpLd = 0x03,
    OpSt = 0x04,
    OpAdd = 0x05,
    OpSub = 0x06,
    OpInc = 0x07,
    OpDec = 0x08,
    OpNeg = 0x09,
    OpAnd = 0x0A,
    OpOr = 0x0B,
    OpXor = 0x0C,
    OpNot = 0x0D,
    OpShl = 0x0E,
    OpShr = 0x0F,
    OpSar = 0x10,
    OpCmp = 0x11,
    OpGoto = 0x12,
    OpGosbvl = 0x13,
    OpRtn = 0x14,
    OpJe = 0x15,
    OpJne = 0x16,
    OpJl = 0x17,
    OpJle = 0x18,
    OpJg = 0x19,
    OpJge = 0x1A,
    OpJb = 0x1B,
    OpJbe = 0x1C,
    OpJa = 0x1D,
    OpJae = 0x1E,
    OpPush = 0x1F,
    OpPop = 0x20,
    // Indirect forms: jump/call to the address held in a register rather than a fixed operand.
    // Needed because `rtn`'s own "pop the return address, then jump to it" order can't be
    // reordered around extra pushes (e.g. a wide return value's chunks) any other way - see
    // SaturnCodegen.cpp's emitEpilogueAndReturn() - and because a call through a function
    // pointer (`ir::ExprKind::CallPtr`) has no fixed label to begin with.
    OpJmpr = 0x21,
    OpGosbvlr = 0x22,
    // Narrower memory access: `char`/`short` are real 1-/2-byte storage on this backend (its
    // registers are real byte addresses, matching SaturnCodegen.h's byte-based typeWidths()),
    // so a plain 4-byte `ld`/`st` would read/write past a narrower slot's own storage. `ldb`/
    // `ldh` zero-extend into the destination register; `stb`/`sth` write only the source's low
    // 1/2 bytes.
    OpLdb = 0x23,
    OpStb = 0x24,
    OpLdh = 0x25,
    OpSth = 0x26,
};

// `kNoBase` in a `ld`/`st`'s baseReg byte means the displacement field is an absolute address
// instead of being added to a base register's value.
constexpr uint8_t kNoBase = 0xFF;

// --- Two-pass assembly ----------------------------------------------------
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
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    bool isEquate(const std::string &name) const { return equates_.count(name) != 0; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N" pseudo-op (see
    // Line::DebugLine), in program order - which is also address order.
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
                if (line.srcLine <= 0) throw;
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void define(const std::string &name, uint32_t value) {
        if (!defined_.insert(name).second) fail("symbol '" + name + "' is defined more than once");
        labels_[name] = value;
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) define(lbl, orgBase_ + offset_);
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                std::string externalName;
                uint32_t v = evalExpr(line.exprList.at(0), &externalName);
                if (!externalName.empty()) fail("equate '" + line.equateName + "' can't use external symbol '" + externalName + "'");
                equates_.insert(line.equateName);
                define(line.equateName, v);
                return;
            }
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                offset_ = 0;
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emitReloc(e);
                return;
            case Line::Dh:
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(evalPlain(e, "dh", -32768, 65535)));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(evalPlain(e, "db", -128, 255)));
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                // No byte emitted, `offset_` untouched - this marker just attributes whatever
                // address the NEXT real instruction lands at to a source line, same as a label
                // would.
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress, externalName);
            if (wasExternal && externalName) {
                if (!externalName->empty() && *externalName != syl.text) {
                    fail("an expression can refer to at most one external symbol");
                }
                if (syl.sign == '-') fail("external symbol '" + syl.text + "' can't be subtracted");
                *externalName = syl.text;
            }
            if (wasLocalAddress && needsBaseShift) {
                if (syl.sign == '-') {
                    fail("a label address can't be subtracted in a relocatable object");
                }
                if (*needsBaseShift) fail("an expression can add at most one label address in a relocatable object");
                *needsBaseShift = true;
            }
            if (syl.sign == '-') {
                total -= v;
            } else {
                total += v;
            }
        }
        return total;
    }

    // A value that holds no address (a `db`/`dh` datum or a shift count): every symbol in it must
    // be an equate, and the result must fit `[lo, hi]`.
    long evalPlain(const std::vector<Syllable> &syls, const std::string &what, long lo, long hi) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t raw = evalExpr(syls, &externalName, &needsBaseShift);
        if (stage_ == 2 && !externalName.empty()) fail("'" + what + "' can't hold external symbol '" + externalName + "'");
        if (stage_ == 2) requireNoLabels(syls, what);
        long v = raw > 0x7FFFFFFFu ? static_cast<long>(static_cast<int32_t>(raw)) : static_cast<long>(raw);
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail("'" + what + "' value " + std::to_string(v) + " is out of range (" + std::to_string(lo) + " to " +
                 std::to_string(hi) + ")");
        }
        return v;
    }

    void requireNoLabels(const std::vector<Syllable> &syls, const std::string &what) {
        for (const auto &s : syls) {
            if (s.kind == SylKind::Group) requireNoLabels(s.group, what);
            if (s.kind == SylKind::Symbol && labels_.count(s.text) && !equates_.count(s.text)) {
                fail("'" + what + "' can't hold the address of '" + s.text + "'");
            }
        }
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress, std::string *externalSlot) {
        if (syl.kind == SylKind::Group) {
            std::string inner;
            bool innerShift = false;
            uint32_t v = evalExpr(syl.group, externalSlot ? &inner : nullptr, externalSlot ? &innerShift : nullptr);
            if (!inner.empty() || innerShift) fail("a symbol address can't be used inside parentheses");
            return v;
        }
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && !equates_.count(syl.text)) *wasLocalAddress = true;
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_) {
                *wasExternal = true;
                return 0;
            }
            fail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    static uint32_t parseNumber(const std::string &t) {
        bool hex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
        unsigned long long v = 0;
        try {
            v = std::stoull(hex ? t.substr(2) : t, nullptr, hex ? 16 : 10);
        } catch (const std::out_of_range &) {
            v = ~0ULL;
        }
        if (v > 0xFFFFFFFFULL) fail("number '" + t + "' doesn't fit in 32 bits");
        return static_cast<uint32_t>(v);
    }

    // --- byte emission (little-endian) -----------------------------------
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint16_t v) {
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }
    void emit32(uint32_t v) {
        emit16(static_cast<uint16_t>(v & 0xFFFF));
        emit16(static_cast<uint16_t>((v >> 16) & 0xFFFF));
    }
    void emitReloc(const std::vector<Syllable> &expr) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(expr, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, ".."});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName});
        }
        emit32(v);
    }

    static void requireCount(const std::vector<Operand> &ops, size_t n, const std::string &mnemonic) {
        if (ops.size() != n) {
            fail("'" + mnemonic + "' takes " + std::to_string(n) + (n == 1 ? " operand" : " operands") + ", got " +
                 std::to_string(ops.size()));
        }
    }

    static uint8_t regOf(const Operand &op, const std::string &mnemonic) {
        if (op.kind == Operand::Value && op.expr.size() == 1 && op.expr[0].kind == SylKind::Symbol) {
            fail("'" + mnemonic + "' needs a register operand (a, b, c, d0 or d1), not '" + op.expr[0].text + "'");
        }
        if (op.kind != Operand::Reg) fail("'" + mnemonic + "' needs a register operand");
        return static_cast<uint8_t>(op.reg);
    }

    // SRC operand: tag byte (0 = register, 1 = value) + payload. A shift's value operand is a
    // count, 0-31.
    void emitSrc(const Operand &op, const std::string &mnemonic, bool isShift = false) {
        if (op.kind == Operand::Reg) {
            emit8(0);
            emit8(static_cast<uint8_t>(op.reg));
            return;
        }
        if (op.kind != Operand::Value) fail("'" + mnemonic + "': operand can't be a memory reference here");
        emit8(1);
        if (isShift) {
            emit32(static_cast<uint32_t>(evalPlain(op.expr, mnemonic + " count", 0, 31)));
            return;
        }
        emitReloc(op.expr);
    }

    void encodeMemOperand(const Operand &mem, const std::string &mnemonic) {
        if (mem.kind != Operand::Bracket) fail("'" + mnemonic + "' needs a '[...]' memory operand");
        emit8(mem.baseReg < 0 ? kNoBase : static_cast<uint8_t>(mem.baseReg));
        if (mem.disp.empty()) {
            if (mem.baseReg < 0) fail("'" + mnemonic + "': empty memory operand");
            emit32(0);
        } else {
            emitReloc(mem.disp);
        }
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        if (mnemonic == "halt" || mnemonic == "rtn") {
            requireCount(ops, 0, mnemonic);
            emit8(mnemonic == "halt" ? OpHalt : OpRtn);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> regOnly = {
            {"clr", OpClr}, {"inc", OpInc},    {"dec", OpDec},       {"neg", OpNeg},
            {"not", OpNot}, {"pop", OpPop},    {"jmpr", OpJmpr},     {"gosbvlr", OpGosbvlr},
        };
        if (auto it = regOnly.find(mnemonic); it != regOnly.end()) {
            requireCount(ops, 1, mnemonic);
            emit8(it->second);
            emit8(regOf(ops[0], mnemonic));
            return;
        }
        static const std::unordered_map<std::string, uint8_t> regAndSrc = {
            {"mov", OpMov}, {"add", OpAdd}, {"sub", OpSub}, {"and", OpAnd}, {"or", OpOr},
            {"xor", OpXor}, {"shl", OpShl}, {"shr", OpShr}, {"sar", OpSar}, {"cmp", OpCmp},
        };
        if (auto it = regAndSrc.find(mnemonic); it != regAndSrc.end()) {
            requireCount(ops, 2, mnemonic);
            emit8(it->second);
            emit8(regOf(ops[0], mnemonic));
            bool isShift = it->second == OpShl || it->second == OpShr || it->second == OpSar;
            emitSrc(ops[1], mnemonic, isShift);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> branches = {
            {"goto", OpGoto}, {"gosbvl", OpGosbvl}, {"je", OpJe}, {"jne", OpJne}, {"jl", OpJl},
            {"jle", OpJle},   {"jg", OpJg},         {"jge", OpJge}, {"jb", OpJb}, {"jbe", OpJbe},
            {"ja", OpJa},     {"jae", OpJae},
        };
        if (auto it = branches.find(mnemonic); it != branches.end()) {
            requireCount(ops, 1, mnemonic);
            if (ops[0].kind != Operand::Value) {
                fail("'" + mnemonic + "' needs a plain address operand" +
                     (ops[0].kind == Operand::Reg ? " (use 'jmpr'/'gosbvlr' to go through a register)" : ""));
            }
            emit8(it->second);
            emitReloc(ops[0].expr);
            return;
        }
        if (mnemonic == "push") {
            requireCount(ops, 1, mnemonic);
            emit8(OpPush);
            emitSrc(ops[0], mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> loads = {
            {"ld", OpLd}, {"ldb", OpLdb}, {"ldh", OpLdh},
        };
        if (auto it = loads.find(mnemonic); it != loads.end()) {
            requireCount(ops, 2, mnemonic);
            emit8(it->second);
            emit8(regOf(ops[0], mnemonic));
            encodeMemOperand(ops[1], mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> stores = {
            {"st", OpSt}, {"stb", OpStb}, {"sth", OpSth},
        };
        if (auto it = stores.find(mnemonic); it != stores.end()) {
            requireCount(ops, 2, mnemonic);
            emit8(it->second);
            encodeMemOperand(ops[0], mnemonic);
            emitSrc(ops[1], mnemonic);
            return;
        }
        if (isRealSaturnOnly(mnemonic)) {
            fail("'" + mnemonic + "' is a real HP Saturn instruction, but this backend's dialect is a simplified "
                 "word-level model that doesn't encode real Saturn nibble code (see docs/platforms.md)");
        }
        fail("unknown instruction '" + mnemonic + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::unordered_set<std::string> defined_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kSaturnCoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    for (const auto &kv : a.labels()) {
        if (a.isEquate(kv.first)) continue;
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
        obj.relocations.push_back({r.offset, r.symbolName, kSaturnRelocAbs32});
    }
    return obj;
}

std::string writeCoff(const Assembler &a) { return CoffFormatWriter().write(buildObjectFile(a)); }

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.cpp's own writeDebugMap(), which this
// mirrors - minus any RELATIVE-flag/base-shift handling, since labels() already holds plain
// final addresses for a whole-program org kSaturnBaseAddress compile). `symbols` is the exact
// (label, isFunc) list the codegen's own debugSymbols_ collects, not a prefix guess over every
// label this assembler ever sees.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                           const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "FN_"/"G_" - see label()
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleSaturn(const std::string &asmText, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    if (!allowExternal) {
        const auto &bytes = assembler.bytes();
        return std::string(bytes.begin(), bytes.end());
    }
    return writeCoff(assembler);
}

ObjectFile assembleSaturnObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assembleSaturnDebugMap(const std::string &asmText, const std::string &sourcePath,
                                    const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
