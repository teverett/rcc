#include "Z180Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <optional>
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

namespace rcc {

namespace {

// `msg` without the "Z180Assembler: " prefix, so an error inside an asm block can be re-thrown with
// its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("Z180Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

std::string hex(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ----------------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// `isMemory` records the brackets: `[expr]` is a memory reference (Zilog's `(expr)`).
struct Operand {
    bool isMemory = false;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, RamBase, Ram, Db, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;                            // DebugLine
    std::vector<std::vector<Syllable>> exprList;  // Org/RamBase/Ram (1) / Db (N) / Dw (N)
    std::string mnemonic;                         // Instr
    std::vector<Operand> operands;                // Instr
    int srcLine = 0;                              // C source line inside an asm block, else 0
    std::string text;                             // the statement's own text, for error messages
};

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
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

// The shared grammar's other targets' operand shapes (x86 size words and segment overrides,
// TMS320C6713 `*` operands, `a:b` pairs) mean nothing on the Z180.
Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->memRef() || ctx->farAddr() || ctx->pairHi || ctx->size || ctx->segOuter || ctx->segInner ||
        ctx->expr() == nullptr) {
        fail("operand '" + ctx->getText() + "' isn't a Z180 operand form");
    }
    Operand op;
    op.isMemory = ctx->LBRACKET() != nullptr;
    op.expr = exprToSyllables(ctx->expr());
    return op;
}

std::vector<Syllable> plainExpr(RccAsmParser::OperandContext *ctx, const std::string &directive) {
    Operand op = buildOperand(ctx);
    if (op.isMemory) fail("'" + directive + "' takes plain values, not a bracketed memory operand");
    return op.expr;
}

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());
    if (ctx->PARALLEL() || ctx->predicate()) fail("'||' and '[predicate]' prefixes aren't part of the Z180 dialect");

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    line.text = input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(), stmt->getStop()->getStopIndex()));
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        fail("'='-style equates aren't part of this target's dialect - every Z180 pseudo-register here is a plain "
             "memory label (see Z180Codegen.h), never a fixed compile-time equate");
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) fail("'times' isn't part of this target's dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().size() != 1) fail("'org' needs one plain address operand");
        line.exprList.push_back(plainExpr(instr->operand(0), "org"));
        return line;
    }
    if (mnemonic == "rambase" || mnemonic == "ram") {
        line.kind = mnemonic == "ram" ? Line::Ram : Line::RamBase;
        if (instr->operand().size() != 1) fail("'" + mnemonic + "' needs one plain number operand");
        if (line.kind == Line::Ram && line.labels.size() != 1) {
            fail("'ram' reserves storage for exactly one label, so it needs one");
        }
        line.exprList.push_back(plainExpr(instr->operand(0), mnemonic));
        return line;
    }
    if (mnemonic == "db" || mnemonic == "dw") {
        line.kind = mnemonic == "db" ? Line::Db : Line::Dw;
        if (instr->operand().empty()) fail("'" + mnemonic + "' needs at least one value");
        for (auto *op : instr->operand()) line.exprList.push_back(plainExpr(op, mnemonic));
        return line;
    }
    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address, N).
    if (mnemonic == "__line") {
        if (instr->operand().size() != 1) fail("__line takes exactly one bare non-negative number");
        std::vector<Syllable> syls = plainExpr(instr->operand(0), "__line");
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

// Every name the Z180 gives a register, register pair or flag-register spelling. None of them is
// ever a value: `ld a, (hl)` must not quietly become an immediate load of a symbol named `hl`.
bool isRegisterName(const std::string &name) {
    static const std::unordered_set<std::string> names = {
        "a",  "b",  "c",  "d",   "e",   "h",   "l",   "m",  "i",  "r",  "f",   "ixh", "ixl",
        "iyh", "iyl", "bc", "de", "hl", "sp", "af", "af'", "ix", "iy"};
    return names.count(name) != 0;
}

// A single-syllable, unsigned, bare-identifier expression - the shape a register name takes.
std::optional<std::string> asBareIdent(const std::vector<Syllable> &expr) {
    if (expr.size() != 1) return std::nullopt;
    const Syllable &s = expr[0];
    if (s.sign != 0 || s.kind != SylKind::Symbol) return std::nullopt;
    return toLower(s.text);
}

// A bare register-name operand (no brackets), e.g. `a`, `hl`, `ixh`, `af'`.
std::optional<std::string> bareReg(const Operand &op) {
    if (op.isMemory) return std::nullopt;
    auto name = asBareIdent(op.expr);
    if (!name || !isRegisterName(*name)) return std::nullopt;
    return name;
}

// A bracketed single register, e.g. `[bc]`, `[sp]`, `[c]`, `[ix]`.
std::optional<std::string> memReg(const Operand &op) {
    if (!op.isMemory) return std::nullopt;
    auto name = asBareIdent(op.expr);
    if (!name || !isRegisterName(*name)) return std::nullopt;
    return name;
}

// `[ix+d]`/`[iy-d]`/`[ix]`: returns the prefix byte (0xDD/0xFD) and the displacement expression
// (empty for a bare `[ix]`).
std::optional<std::pair<uint8_t, std::vector<Syllable>>> indexed(const Operand &op) {
    if (!op.isMemory || op.expr.empty()) return std::nullopt;
    const Syllable &base = op.expr[0];
    if (base.sign != 0 || base.kind != SylKind::Symbol) return std::nullopt;
    std::string name = toLower(base.text);
    if (name != "ix" && name != "iy") return std::nullopt;
    std::vector<Syllable> disp(op.expr.begin() + 1, op.expr.end());
    if (!disp.empty() && disp[0].sign == 0) fail("'[" + name + " ...]' needs '+' or '-' before its displacement");
    return std::make_pair(static_cast<uint8_t>(name == "ix" ? 0xDD : 0xFD), disp);
}

// An 8-bit register-field operand: b c d e h l (hl) a, or with an index prefix (ix+d)/(iy+d).
// Unlike the Z80 assembler, `ixh`/`ixl`/`iyh`/`iyl` are rejected outright (see the `halves` lookup
// below): real Z180 silicon doesn't implement any of the Z80's undocumented opcodes, and the
// index-register halves are themselves undocumented (they only work on the real Z80 because its
// DD/FD-prefixed instructions decode H/L's bit pattern without checking for (HL)'s own code 6;
// the Z180 either doesn't share that quirk or Zilog never committed to it). `code` is the 3-bit
// field.
struct R8 {
    uint8_t code = 0;
    uint8_t prefix = 0;  // 0, 0xDD or 0xFD
    bool hasDisp = false;
    std::vector<Syllable> disp;
    bool isHL = false;  // plain h or l
    bool isMemHL = false;
};

std::optional<R8> asR8(const Operand &op) {
    R8 r;
    if (auto name = bareReg(op)) {
        static const std::unordered_map<std::string, uint8_t> plain = {
            {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"m", 6}, {"a", 7}};
        static const std::unordered_set<std::string> halves = {"ixh", "ixl", "iyh", "iyl"};
        if (auto it = plain.find(*name); it != plain.end()) {
            r.code = it->second;
            r.isHL = r.code == 4 || r.code == 5;
            r.isMemHL = r.code == 6;
            return r;
        }
        if (halves.count(*name)) {
            fail("'" + *name + "' doesn't exist on the Z180 - the Z80's index-register halves are one of its "
                 "undocumented opcodes, and the Z180 doesn't implement any of those");
        }
        return std::nullopt;
    }
    if (auto name = memReg(op); name && *name == "hl") {
        r.code = 6;
        r.isMemHL = true;
        return r;
    }
    if (auto idx = indexed(op)) {
        r.code = 6;
        r.prefix = idx->first;
        r.hasDisp = true;
        r.disp = idx->second;
        return r;
    }
    return std::nullopt;
}

// A pending fixup that buildObjectFile() turns into an ObjRelocation: `byteOffset` into bytes(),
// `symbolName` the unresolved reference (or ".."/"..d" for a same-file code/RAM address's
// base-shift).
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
};

// Mnemonics of the Z180's relatives that the Z180 doesn't have. The Z180 is Z80-compatible plus
// 13 mnemonics of its own (handled as ordinary instructions below, not listed here) for its
// on-chip MMU/DMA/timer/serial peripherals; it implements none of the Z280/eZ80's further
// additions, so those stay rejected exactly as the plain Z80 assembler rejects them (Z80Assembler.cpp).
const std::unordered_map<std::string, std::string> &foreignMnemonics() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        const char *i8080[] = {"mov",  "mvi", "lxi", "lda", "sta", "lhld", "shld", "ldax", "stax", "inr",
                               "dcr",  "inx", "dcx", "dad", "adi", "aci",  "sui",  "sbi",  "ani",  "xri",
                               "ori",  "cma", "stc", "cmc", "ral", "rar",  "ana",  "xra",  "ora",  "sbb",
                               "cmp",  "jmp", "jnz", "jz",  "jnc", "jc",   "jpo",  "jpe",  "jm",   "cnz",
                               "cz",   "cnc", "cc",  "cpo", "cpe", "cm",   "rnz",  "rz",   "rnc",  "rc",
                               "rpo",  "rpe", "rp",  "rm",  "pchl", "sphl", "xchg", "xthl", "hlt"};
        for (const char *m : i8080) t[m] = "it's an Intel 8080 mnemonic; this target uses Zilog's Z80/Z180 mnemonics";
        for (const char *m : {"rim", "sim"}) t[m] = "it exists only on the 8085";
        t["sll"] = "it's one of the Z80's undocumented opcodes, and the Z180 doesn't implement any of those";
        // Z280/eZ80 additions to the instruction set that the Z180 doesn't implement.
        for (const char *m : {"lea", "pea", "stmix", "rsmix", "multu", "divu", "ldw", "exts", "ldctl"}) {
            t[m] = "it belongs to a later Zilog processor (Z280/eZ80), not the Z180";
        }
        return t;
    }();
    return table;
}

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
    bool isRamLabel(const std::string &name) const { return ramLabels_.count(name) != 0; }
    uint32_t ramSize() const { return ramCursor_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N" pseudo-op, in program order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        ramBase_ = 0;
        ramCursor_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                if (line.srcLine <= 0) throw;
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            if (stage_ == 1 && labels_.count(lbl)) fail("label '" + lbl + "' is defined more than once");
            if (isRegisterName(toLower(lbl))) fail("'" + lbl + "' is a register name and can't be a label");
            if (line.kind == Line::Ram) {
                labels_[lbl] = ramBase_ + ramCursor_;
                ramLabels_.insert(lbl);
            } else {
                labels_[lbl] = orgBase_ + offset_;
            }
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::RamBase:
                if (ramCursor_ != 0) fail("'rambase' must come before every 'ram' line");
                ramBase_ = constant(line.exprList.at(0), "rambase", "address");
                if (stage_ == 2 && allowExternal_ && ramBase_ != 0) {
                    fail("'rambase' can't be used in a relocatable object - the linker places its RAM");
                }
                return;
            case Line::Ram: {
                uint32_t size = constant(line.exprList.at(0), "ram", "byte count");
                if (size == 0 || size > 0x10000) fail("'ram' needs a byte count of 1-65536");
                ramCursor_ += size;
                if (stage_ == 2 && ramBase_ + ramCursor_ > 0x10000) {
                    fail("'ram' storage runs past the end of the Z180's 64KB address space");
                }
                return;
            }
            case Line::Org:
                orgBase_ = constant(line.exprList.at(0), "org", "address");
                if (stage_ == 2 && orgBase_ > 0xFFFF) fail("'org' address " + hex(orgBase_) + " is past 0xffff");
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emitImm8(e, "db");
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit16(e, "dw", Range::Data);
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // --- expressions ------------------------------------------------------

    // In object mode (`allowExternal_`), any local-address reference, not just an external one,
    // needs a relocation once linked. Local addresses count +1 when added and -1 when subtracted,
    // so a difference of two labels is a plain constant; at most one external symbol may appear,
    // and only added.
    // A `ram` label is counted separately (`ramWeight`): it relocates against "..d", this object's
    // RAM base, rather than "..", and `needsRamShift` reports it.
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                      bool *needsBaseShift = nullptr, bool *needsRamShift = nullptr) {
        int localWeight = 0;
        int ramWeight = 0;
        std::string external;
        uint32_t v = evalTerms(syls, false, localWeight, ramWeight, external);
        if (stage_ == 2 && allowExternal_) {
            if ((localWeight != 0 && localWeight != 1) || (ramWeight != 0 && ramWeight != 1) ||
                (localWeight == 1 && ramWeight == 1)) {
                fail("this expression combines relocatable addresses in a way the linker can't patch");
            }
            if (!external.empty() && (localWeight != 0 || ramWeight != 0)) {
                fail("this expression adds a local address to external symbol '" + external +
                     "', which the linker can't patch");
            }
        }
        if (externalName) *externalName = external;
        if (needsBaseShift) *needsBaseShift = localWeight == 1;
        if (needsRamShift) {
            *needsRamShift = ramWeight == 1;
        } else if (stage_ == 2 && ramWeight == 1) {
            fail("a 'ram' label's address only fits a 16-bit address or value field");
        }
        return v;
    }

    uint32_t evalTerms(const std::vector<Syllable> &syls, bool negated, int &localWeight, int &ramWeight,
                       std::string &external) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool neg = negated != (syl.sign == '-');
            if (syl.kind == SylKind::Group) {
                total += evalTerms(syl.group, neg, localWeight, ramWeight, external);
                continue;
            }
            uint32_t v = 0;
            if (syl.kind == SylKind::Number) {
                v = parseNumber(syl.text);
            } else if (auto it = labels_.find(syl.text); it != labels_.end()) {
                v = it->second;
                if (allowExternal_) (ramLabels_.count(syl.text) ? ramWeight : localWeight) += neg ? -1 : 1;
            } else if (isRegisterName(toLower(syl.text))) {
                fail("'" + syl.text + "' is a register and can't be used as a value");
            } else if (stage_ == 2) {
                if (!allowExternal_) fail("undefined symbol '" + syl.text + "'");
                if (neg) fail("external symbol '" + syl.text + "' can't be subtracted");
                if (!external.empty()) {
                    fail("an expression can refer to only one external symbol ('" + external + "' and '" + syl.text +
                         "')");
                }
                external = syl.text;
            }
            total = neg ? total - v : total + v;
        }
        return total;
    }

    static uint32_t parseNumber(const std::string &t) {
        bool isHex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
        unsigned long long v = 0;
        try {
            v = std::stoull(isHex ? t.substr(2) : t, nullptr, isHex ? 16 : 10);
        } catch (const std::out_of_range &) {
            fail("number '" + t + "' is too large");
        }
        if (v > 0xFFFFFFFFull) fail("number '" + t + "' is too large");
        return static_cast<uint32_t>(v);
    }

    // A value written where Zilog syntax would mean memory: `(nn)` as a whole operand.
    static void rejectParenthesizedOperand(const Operand &op, const std::string &mnemonic) {
        if (!op.isMemory && op.expr.size() == 1 && op.expr[0].kind == SylKind::Group && op.expr[0].sign == 0) {
            fail("'" + mnemonic + "': a whole operand in parentheses is Zilog's memory syntax - this dialect writes "
                 "memory operands in brackets, e.g. [hl] or [label]; drop the parentheses for a value");
        }
    }

    // A constant field (port, bit number, interrupt mode, restart address, displacement):
    // never a relocatable address.
    uint32_t constant(const std::vector<Syllable> &e, const std::string &mnemonic, const std::string &what) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2 && (needsBaseShift || !externalName.empty())) {
            fail("'" + mnemonic + "': the " + what + " must be a constant, not an address");
        }
        return v;
    }

    // --- byte emission --------------------------------------------

    void emit8(uint8_t b) {
        if (stage_ == 2 && orgBase_ + offset_ > 0xFFFF) {
            fail("address " + hex(orgBase_ + offset_) + " is past the end of the Z180's 64KB address space");
        }
        bytes_.push_back(b);
        offset_ += 1;
    }

    void emitPrefix(uint8_t prefix) {
        if (prefix) emit8(prefix);
    }

    static bool fitsByte(uint32_t v) {
        auto s = static_cast<int32_t>(v);
        return s >= -128 && s <= 255;
    }

    // An 8-bit immediate: a constant in -128..255. A relocatable address has no single-byte value
    // the linker can patch.
    void emitImm8(const std::vector<Syllable> &e, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (allowExternal_ && (needsBaseShift || !externalName.empty())) {
                fail("'" + mnemonic + "': a relocatable address doesn't fit in a byte");
            }
            if (!fitsByte(v)) {
                fail("'" + mnemonic + "': value " + std::to_string(static_cast<int32_t>(v)) +
                     " doesn't fit in a byte (-128..255)");
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // An index displacement d in (IX+d)/(IY+d): a signed constant, -128..127.
    void emitDisp(const std::vector<Syllable> &disp, const std::string &mnemonic) {
        if (disp.empty()) {
            emit8(0);
            return;
        }
        uint32_t v = constant(disp, mnemonic, "index displacement");
        auto s = static_cast<int32_t>(v);
        if (stage_ == 2 && (s < -128 || s > 127)) {
            fail("'" + mnemonic + "': index displacement " + std::to_string(s) + " is out of range (-128..127)");
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // Address: a jump/call/load/store target, 0..0xffff. Data: an `ld rr,nn`/`dw` value, which
    // may also be a negative 16-bit constant (-32768..-1).
    enum class Range { Address, Data };

    void emit16(const std::vector<Syllable> &e, const std::string &mnemonic, Range range) {
        std::string externalName;
        bool needsBaseShift = false;
        bool needsRamShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift, &needsRamShift);
        if (stage_ == 2) {
            auto s = static_cast<int32_t>(v);
            if (range == Range::Data && (s < -32768 || s > 0xFFFF)) {
                fail("'" + mnemonic + "': value " + std::to_string(s) + " doesn't fit in 16 bits (-32768..65535)");
            }
            if (range == Range::Address && v > 0xFFFF) {
                fail("'" + mnemonic + "': address " + hex(v) +
                     " is outside the Z180's 64KB address space (0x0000-0xffff)");
            }
            if (allowExternal_) {
                if (needsBaseShift) relocations_.push_back({offset_, ".."});
                if (needsRamShift) relocations_.push_back({offset_, "..d"});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName});
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // JR/DJNZ's signed displacement from the next instruction (this one is two bytes long).
    void emitRelative(const Operand &op, const std::string &mnemonic) {
        requireValue(op, mnemonic, "a branch target");
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t target = evalExpr(op.expr, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (!externalName.empty()) {
                fail("'" + mnemonic + "' can't reach external symbol '" + externalName +
                     "' - a relative branch target must be in the same object; use 'jp'");
            }
            if (allowExternal_ && !needsBaseShift) {
                fail("'" + mnemonic + "' needs a label in this object as its target, not an absolute address");
            }
        }
        auto disp = static_cast<int32_t>(target - (orgBase_ + offset_ + 1));
        if (stage_ == 2 && (disp < -128 || disp > 127)) {
            fail("'" + mnemonic + "': branch target is " + std::to_string(disp) +
                 " bytes away, out of range (-128..127 from the next instruction)");
        }
        emit8(static_cast<uint8_t>(disp & 0xFF));
    }

    // --- operand helpers --------------------------------------------

    static void requireCount(const std::vector<Operand> &ops, size_t want, const std::string &mnemonic) {
        if (ops.size() != want) {
            fail("'" + mnemonic + "' takes " + std::to_string(want) + " operand(s), not " + std::to_string(ops.size()));
        }
    }

    // An immediate/address operand: no brackets, not a register name, not Zilog's `(nn)`.
    void requireValue(const Operand &op, const std::string &mnemonic, const std::string &what) {
        if (op.isMemory) fail("'" + mnemonic + "': this operand must be " + what + ", not a memory reference");
        if (auto name = asBareIdent(op.expr); name && isRegisterName(*name) && !labels_.count(op.expr[0].text)) {
            fail("'" + mnemonic + "': '" + *name + "' is a register; this operand must be " + what);
        }
        rejectParenthesizedOperand(op, mnemonic);
    }

    [[noreturn]] void badOperands(const std::string &mnemonic, const std::string &valid) {
        fail("'" + mnemonic + "' has no form with these operands (valid: " + valid + ")");
    }

    // The bracketed port operand of IN/OUT: `[c]` or `[n]`.
    bool isPortC(const Operand &op) {
        auto name = memReg(op);
        return name && *name == "c";
    }

    void emitPort(const Operand &op, const std::string &mnemonic) {
        if (!op.isMemory) fail("'" + mnemonic + "': the port must be in brackets, [n] or [c]");
        if (auto name = memReg(op)) fail("'" + mnemonic + "': '[" + *name + "]' isn't a port - use [c] or [n]");
        uint32_t port = constant(op.expr, mnemonic, "port number");
        if (stage_ == 2 && port > 0xFF) {
            fail("'" + mnemonic + "': port " + std::to_string(static_cast<int32_t>(port)) + " is out of range (0-255)");
        }
        emit8(static_cast<uint8_t>(port & 0xFF));
    }

    // 16-bit register pair field: bc=0 de=1 hl=2 sp=3, with hl/sp replaced as the caller says.
    static std::optional<uint8_t> pairField(const std::string &name, const std::vector<std::string> &order) {
        auto it = std::find(order.begin(), order.end(), name);
        if (it == order.end()) return std::nullopt;
        return static_cast<uint8_t>(it - order.begin());
    }

    static uint8_t indexPrefix(const std::string &name) { return name == "ix" ? 0xDD : 0xFD; }

    // Two R8 operands of one instruction (LD r,r'): an (IX+d)/(IY+d) operand selects the prefix,
    // and can't be mixed with another memory operand. There's no index-register-half case to
    // reconcile here (unlike the Z80 assembler): asR8() above already rejects ixh/ixl/iyh/iyl
    // outright.
    uint8_t combinePrefix(const R8 &x, const R8 &y, const std::string &mnemonic) {
        if (x.hasDisp && y.hasDisp) fail("'" + mnemonic + "' can't move memory to memory");
        if ((x.hasDisp || x.isMemHL) && (y.hasDisp || y.isMemHL)) fail("'" + mnemonic + "' can't move memory to memory");
        if (x.hasDisp) return x.prefix;
        if (y.hasDisp) return y.prefix;
        return 0;
    }

    // Emits prefix, opcode (base | code << shift) and, for (IX+d), the displacement.
    void emitR8Op(const R8 &r, uint8_t base, int shift, const std::string &mnemonic) {
        emitPrefix(r.prefix);
        emit8(static_cast<uint8_t>(base | (r.code << shift)));
        if (r.hasDisp) emitDisp(r.disp, mnemonic);
    }

    // The 8-bit ALU group: ADD/ADC/SUB/SBC/AND/XOR/OR/CP with source r, n, (HL), (IX+d), or an
    // index half. `alu` is the 3-bit operation field.
    void emitAlu(uint8_t alu, const Operand &src, const std::string &mnemonic) {
        if (auto r = asR8(src)) {
            emitR8Op(*r, static_cast<uint8_t>(0x80 | (alu << 3)), 0, mnemonic);
            return;
        }
        if (auto name = bareReg(src)) fail("'" + mnemonic + "': '" + *name + "' isn't an 8-bit operand it accepts");
        if (src.isMemory) fail("'" + mnemonic + "' reads memory only through [hl], [ix+d] or [iy+d]");
        requireValue(src, mnemonic, "an 8-bit value");
        emit8(static_cast<uint8_t>(0xC6 | (alu << 3)));
        emitImm8(src.expr, mnemonic);
    }

    // The CB-prefixed rotate/shift group and BIT/SET/RES: (IX+d) puts the displacement between
    // CB and the opcode.
    void emitCB(const R8 &r, uint8_t op, const std::string &mnemonic) {
        if (r.hasDisp) {
            emit8(r.prefix);
            emit8(0xCB);
            emitDisp(r.disp, mnemonic);
            emit8(static_cast<uint8_t>(op | 6));
            return;
        }
        emit8(0xCB);
        emit8(static_cast<uint8_t>(op | r.code));
    }

    std::optional<uint8_t> condition(const Operand &op, bool relative) {
        static const std::vector<std::string> all = {"nz", "z", "nc", "c", "po", "pe", "p", "m"};
        if (op.isMemory) return std::nullopt;
        auto name = asBareIdent(op.expr);
        if (!name) return std::nullopt;
        auto it = std::find(all.begin(), all.end(), *name);
        if (it == all.end()) return std::nullopt;
        auto cc = static_cast<uint8_t>(it - all.begin());
        if (relative && cc > 3) fail("'" + *name + "' isn't a condition 'jr' can test (nz, z, nc, c)");
        return cc;
    }

    uint8_t requireCondition(const Operand &op, const std::string &mnemonic, bool relative) {
        if (auto cc = condition(op, relative)) return *cc;
        std::string text = op.expr.size() == 1 && op.expr[0].kind == SylKind::Symbol ? op.expr[0].text : "operand";
        fail("'" + text + "' isn't a '" + mnemonic + "' condition (" +
             (relative ? "nz, z, nc, c" : "nz, z, nc, c, po, pe, p, m") + ")");
    }

    // --- instructions -----------------------------------------------

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        if (auto bad = foreignMnemonics().find(mnemonic); bad != foreignMnemonics().end()) {
            fail("'" + mnemonic + "' isn't a Z180 instruction - " + bad->second);
        }
        static const std::unordered_map<std::string, std::vector<uint8_t>> implied = {
            {"nop", {0x00}},        {"halt", {0x76}},       {"di", {0xF3}},         {"ei", {0xFB}},
            {"daa", {0x27}},        {"cpl", {0x2F}},        {"ccf", {0x3F}},        {"scf", {0x37}},
            {"rlca", {0x07}},       {"rrca", {0x0F}},       {"rla", {0x17}},        {"rra", {0x1F}},
            {"exx", {0xD9}},        {"neg", {0xED, 0x44}},  {"reti", {0xED, 0x4D}}, {"retn", {0xED, 0x45}},
            {"rld", {0xED, 0x6F}},  {"rrd", {0xED, 0x67}},  {"ldi", {0xED, 0xA0}},  {"ldir", {0xED, 0xB0}},
            {"ldd", {0xED, 0xA8}},  {"lddr", {0xED, 0xB8}}, {"cpi", {0xED, 0xA1}},  {"cpir", {0xED, 0xB1}},
            {"cpd", {0xED, 0xA9}},  {"cpdr", {0xED, 0xB9}}, {"ini", {0xED, 0xA2}},  {"inir", {0xED, 0xB2}},
            {"ind", {0xED, 0xAA}},  {"indr", {0xED, 0xBA}}, {"outi", {0xED, 0xA3}}, {"otir", {0xED, 0xB3}},
            {"outd", {0xED, 0xAB}}, {"otdr", {0xED, 0xBB}},
            // The Z180's own additions (Zilog/Hitachi HD64180/Z8018x User Manual): SLP halts the
            // clock until a reset or unmasked interrupt: OTIM/OTIMR/OTDM/OTDMR are OTIR/OTDR's
            // fixed-timing-state cousins, each outputting [HL] to port [C] and incrementing
            // (OTIM/OTIMR) or decrementing (OTDM/OTDMR) both, repeating until B=0 only for the
            // "R" forms.
            {"slp", {0xED, 0x76}},
            {"otim", {0xED, 0x83}}, {"otimr", {0xED, 0x93}}, {"otdm", {0xED, 0x8B}}, {"otdmr", {0xED, 0x9B}},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            if (!ops.empty()) {
                std::string hint = mnemonic == "cpi" ? " - the 8080's compare-immediate is 'cp n' on the Z180" : "";
                fail("'" + mnemonic + "' takes no operand" + hint);
            }
            for (uint8_t b : it->second) emit8(b);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> aluOps = {
            {"add", 0}, {"adc", 1}, {"sub", 2}, {"sbc", 3}, {"and", 4}, {"xor", 5}, {"or", 6}, {"cp", 7}};
        // No "sll" (0x30): the Z80's undocumented SLL doesn't exist on the Z180 (see
        // foreignMnemonics() above).
        static const std::unordered_map<std::string, uint8_t> shiftOps = {
            {"rlc", 0x00}, {"rrc", 0x08}, {"rl", 0x10}, {"rr", 0x18}, {"sla", 0x20}, {"sra", 0x28}, {"srl", 0x38}};
        static const std::unordered_map<std::string, uint8_t> bitOps = {{"bit", 0x40}, {"res", 0x80}, {"set", 0xC0}};

        if (mnemonic == "ld") return encodeLd(ops);
        if (mnemonic == "push" || mnemonic == "pop") {
            requireCount(ops, 1, mnemonic);
            auto name = bareReg(ops[0]);
            uint8_t base = mnemonic == "push" ? 0xC5 : 0xC1;
            if (name && (*name == "ix" || *name == "iy")) {
                emit8(indexPrefix(*name));
                emit8(static_cast<uint8_t>(base | 0x20));
                return;
            }
            auto rp = name ? pairField(*name, {"bc", "de", "hl", "af"}) : std::nullopt;
            if (!rp) badOperands(mnemonic, "bc, de, hl, af, ix, iy");
            emit8(static_cast<uint8_t>(base | (*rp << 4)));
            return;
        }
        if (mnemonic == "ex") {
            requireCount(ops, 2, mnemonic);
            auto a = bareReg(ops[0]);
            auto b = bareReg(ops[1]);
            if (a && b && *a == "de" && *b == "hl") return emit8(0xEB);
            if (a && b && *a == "af" && *b == "af'") return emit8(0x08);
            if (auto m = memReg(ops[0]); m && *m == "sp" && b) {
                if (*b == "hl") return emit8(0xE3);
                if (*b == "ix" || *b == "iy") {
                    emit8(indexPrefix(*b));
                    return emit8(0xE3);
                }
            }
            badOperands(mnemonic, "de, hl / af, af' / [sp], hl / [sp], ix / [sp], iy");
        }
        if (mnemonic == "inc" || mnemonic == "dec") {
            requireCount(ops, 1, mnemonic);
            bool inc = mnemonic == "inc";
            if (auto name = bareReg(ops[0])) {
                if (*name == "ix" || *name == "iy") {
                    emit8(indexPrefix(*name));
                    return emit8(inc ? 0x23 : 0x2B);
                }
                if (auto rp = pairField(*name, {"bc", "de", "hl", "sp"})) {
                    return emit8(static_cast<uint8_t>((inc ? 0x03 : 0x0B) | (*rp << 4)));
                }
            }
            auto r = asR8(ops[0]);
            if (!r) badOperands(mnemonic, "r, [hl], [ix+d], [iy+d], ixh/ixl/iyh/iyl, bc, de, hl, sp, ix, iy");
            return emitR8Op(*r, inc ? 0x04 : 0x05, 3, mnemonic);
        }
        if (auto it = aluOps.find(mnemonic); it != aluOps.end()) {
            uint8_t alu = it->second;
            bool takesA = alu == 0 || alu == 1 || alu == 3;
            if (takesA) {
                if (ops.size() == 2) {
                    auto dst = bareReg(ops[0]);
                    if (dst && *dst == "hl") return encodeHlArith(mnemonic, ops[1]);
                    if (dst && (*dst == "ix" || *dst == "iy") && mnemonic == "add") {
                        auto src = bareReg(ops[1]);
                        auto rp = src ? pairField(*src, {"bc", "de", *dst, "sp"}) : std::nullopt;
                        if (!rp) fail("'add " + *dst + "' adds only bc, de, " + *dst + " or sp");
                        emit8(indexPrefix(*dst));
                        return emit8(static_cast<uint8_t>(0x09 | (*rp << 4)));
                    }
                    if (!dst || *dst != "a") {
                        fail("'" + mnemonic + "' needs 'a'" + std::string(mnemonic == "add" ? ", 'hl', 'ix' or 'iy'"
                                                                                             : " or 'hl'") +
                             " as its first operand");
                    }
                    return emitAlu(alu, ops[1], mnemonic);
                }
                fail("'" + mnemonic + "' takes 2 operands ('" + mnemonic + " a, s'), not " + std::to_string(ops.size()));
            }
            if (ops.size() == 2) {
                fail("'" + mnemonic + "' takes 1 operand - Zilog writes '" + mnemonic + " s', with 'a' implied");
            }
            requireCount(ops, 1, mnemonic);
            return emitAlu(alu, ops[0], mnemonic);
        }
        if (auto it = shiftOps.find(mnemonic); it != shiftOps.end()) {
            if (ops.empty() && (mnemonic == "rlc" || mnemonic == "rrc")) {
                fail("'" + mnemonic + "' needs an operand - the 8080's accumulator-only '" + mnemonic + "' is '" +
                     mnemonic + "a' on the Z180");
            }
            requireCount(ops, 1, mnemonic);
            auto r = asR8(ops[0]);
            if (!r) badOperands(mnemonic, "r, [hl], [ix+d], [iy+d]");
            return emitCB(*r, it->second, mnemonic);
        }
        if (auto it = bitOps.find(mnemonic); it != bitOps.end()) {
            requireCount(ops, 2, mnemonic);
            requireValue(ops[0], mnemonic, "a bit number (0-7)");
            uint32_t bit = constant(ops[0].expr, mnemonic, "bit number");
            if (stage_ == 2 && bit > 7) {
                fail("'" + mnemonic + "': bit " + std::to_string(static_cast<int32_t>(bit)) + " is out of range (0-7)");
            }
            auto r = asR8(ops[1]);
            if (!r) badOperands(mnemonic, "b, r / b, [hl] / b, [ix+d] / b, [iy+d]");
            return emitCB(*r, static_cast<uint8_t>(it->second | ((bit & 7) << 3)), mnemonic);
        }
        if (mnemonic == "jp") {
            if (ops.size() == 1) {
                if (auto m = memReg(ops[0])) {
                    if (*m == "hl") return emit8(0xE9);
                    if (*m == "ix" || *m == "iy") {
                        emit8(indexPrefix(*m));
                        return emit8(0xE9);
                    }
                    fail("'jp [" + *m + "]' doesn't exist - only jp [hl], jp [ix] and jp [iy] jump through a register");
                }
                if (ops[0].isMemory) fail("'jp' jumps to an address, not through memory - drop the brackets");
                requireValue(ops[0], mnemonic, "an address");
                emit8(0xC3);
                return emit16(ops[0].expr, mnemonic, Range::Address);
            }
            requireCount(ops, 2, mnemonic);
            uint8_t cc = requireCondition(ops[0], mnemonic, false);
            requireValue(ops[1], mnemonic, "an address");
            emit8(static_cast<uint8_t>(0xC2 | (cc << 3)));
            return emit16(ops[1].expr, mnemonic, Range::Address);
        }
        if (mnemonic == "call") {
            if (ops.size() == 2) {
                uint8_t cc = requireCondition(ops[0], mnemonic, false);
                requireValue(ops[1], mnemonic, "an address");
                emit8(static_cast<uint8_t>(0xC4 | (cc << 3)));
                return emit16(ops[1].expr, mnemonic, Range::Address);
            }
            requireCount(ops, 1, mnemonic);
            requireValue(ops[0], mnemonic, "an address");
            emit8(0xCD);
            return emit16(ops[0].expr, mnemonic, Range::Address);
        }
        if (mnemonic == "ret") {
            if (ops.empty()) return emit8(0xC9);
            requireCount(ops, 1, mnemonic);
            return emit8(static_cast<uint8_t>(0xC0 | (requireCondition(ops[0], mnemonic, false) << 3)));
        }
        if (mnemonic == "jr") {
            if (ops.size() == 2) {
                uint8_t cc = requireCondition(ops[0], mnemonic, true);
                emit8(static_cast<uint8_t>(0x20 | (cc << 3)));
                return emitRelative(ops[1], mnemonic);
            }
            requireCount(ops, 1, mnemonic);
            emit8(0x18);
            return emitRelative(ops[0], mnemonic);
        }
        if (mnemonic == "djnz") {
            requireCount(ops, 1, mnemonic);
            emit8(0x10);
            return emitRelative(ops[0], mnemonic);
        }
        if (mnemonic == "rst") {
            requireCount(ops, 1, mnemonic);
            requireValue(ops[0], mnemonic, "a restart address");
            uint32_t p = constant(ops[0].expr, mnemonic, "restart address");
            if (stage_ == 2 && (p > 0x38 || p % 8 != 0)) {
                fail("'rst': " + std::to_string(static_cast<int32_t>(p)) +
                     " isn't a restart address (0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30 or 0x38)");
            }
            return emit8(static_cast<uint8_t>(0xC7 | (p & 0x38)));
        }
        if (mnemonic == "im") {
            requireCount(ops, 1, mnemonic);
            requireValue(ops[0], mnemonic, "an interrupt mode (0, 1 or 2)");
            uint32_t mode = constant(ops[0].expr, mnemonic, "interrupt mode");
            if (stage_ == 2 && mode > 2) {
                fail("'im': mode " + std::to_string(static_cast<int32_t>(mode)) + " doesn't exist (0, 1 or 2)");
            }
            static const uint8_t modes[] = {0x46, 0x56, 0x5E};
            emit8(0xED);
            return emit8(modes[mode > 2 ? 0 : mode]);
        }
        if (mnemonic == "in") {
            requireCount(ops, 2, mnemonic);
            auto dst = bareReg(ops[0]);
            if (isPortC(ops[1])) {
                // No "f" form here, unlike the Z80 assembler: IN F,(C) is one of the Z80's
                // undocumented opcodes, and the Z180 doesn't implement any of those.
                static const std::unordered_map<std::string, uint8_t> regs = {
                    {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"a", 7}};
                auto it = dst ? regs.find(*dst) : regs.end();
                if (it == regs.end()) badOperands(mnemonic, "r, [c] (r = a b c d e h l) / a, [n]");
                emit8(0xED);
                return emit8(static_cast<uint8_t>(0x40 | (it->second << 3)));
            }
            if (!dst || *dst != "a") badOperands(mnemonic, "r, [c] / a, [n] - only 'a' reads a numbered port");
            emit8(0xDB);
            return emitPort(ops[1], mnemonic);
        }
        if (mnemonic == "out") {
            requireCount(ops, 2, mnemonic);
            if (isPortC(ops[0])) {
                // No "out [c], 0" form here, unlike the Z80 assembler: OUT (C),0 is one of the
                // Z80's undocumented opcodes, and the Z180 doesn't implement any of those.
                static const std::unordered_map<std::string, uint8_t> regs = {
                    {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"a", 7}};
                auto src = bareReg(ops[1]);
                auto it = src ? regs.find(*src) : regs.end();
                if (it == regs.end()) badOperands(mnemonic, "[c], r (r = a b c d e h l) / [n], a");
                emit8(0xED);
                return emit8(static_cast<uint8_t>(0x41 | (it->second << 3)));
            }
            auto src = bareReg(ops[1]);
            if (!src || *src != "a") badOperands(mnemonic, "[c], r / [n], a - only 'a' writes a numbered port");
            emit8(0xD3);
            return emitPort(ops[0], mnemonic);
        }
        // --- the Z180's own 13 mnemonics (Zilog/Hitachi HD64180/Z8018x User Manual) ---
        if (mnemonic == "in0" || mnemonic == "out0") {
            requireCount(ops, 2, mnemonic);
            bool isIn = mnemonic == "in0";
            const Operand &regOp = isIn ? ops[0] : ops[1];
            const Operand &portOp = isIn ? ops[1] : ops[0];
            // No [c]/[hl]/f form: only a named 8-bit register, through the on-chip I/O port at
            // the fixed 8-bit address `portOp` names (unlike IN/OUT's [c] port, there's no [hl]
            // form either - the port is always an immediate here).
            static const std::unordered_map<std::string, uint8_t> regs = {
                {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"a", 7}};
            auto name = bareReg(regOp);
            auto it = name ? regs.find(*name) : regs.end();
            if (it == regs.end()) {
                badOperands(mnemonic, isIn ? "r, [n] (r = b c d e h l a)" : "[n], r (r = b c d e h l a)");
            }
            emit8(0xED);
            emit8(static_cast<uint8_t>((isIn ? 0x00 : 0x01) | (it->second << 3)));
            return emitPort(portOp, mnemonic);
        }
        if (mnemonic == "tst") {
            requireCount(ops, 1, mnemonic);
            if (auto r = asR8(ops[0])) {
                if (r->hasDisp) {
                    fail("'tst' has no form for (ix+d)/(iy+d) - only a plain register, [hl] or an "
                         "immediate value");
                }
                emit8(0xED);
                return emit8(static_cast<uint8_t>(0x04 | (r->code << 3)));
            }
            requireValue(ops[0], mnemonic, "an 8-bit value");
            emit8(0xED);
            emit8(0x64);
            return emitImm8(ops[0].expr, mnemonic);
        }
        if (mnemonic == "tstio") {
            requireCount(ops, 1, mnemonic);
            requireValue(ops[0], mnemonic, "an 8-bit value");
            emit8(0xED);
            emit8(0x74);
            return emitImm8(ops[0].expr, mnemonic);
        }
        if (mnemonic == "mlt") {
            requireCount(ops, 1, mnemonic);
            auto name = bareReg(ops[0]);
            auto rp = name ? pairField(*name, {"bc", "de", "hl", "sp"}) : std::nullopt;
            if (!rp) badOperands(mnemonic, "bc, de, hl, sp");
            emit8(0xED);
            return emit8(static_cast<uint8_t>(0x4C | (*rp << 4)));
        }
        fail("unknown instruction '" + mnemonic + "'");
    }

    // ADD/ADC/SBC HL,ss.
    void encodeHlArith(const std::string &mnemonic, const Operand &src) {
        auto name = bareReg(src);
        auto rp = name ? pairField(*name, {"bc", "de", "hl", "sp"}) : std::nullopt;
        if (!rp) fail("'" + mnemonic + " hl' takes bc, de, hl or sp");
        if (mnemonic == "add") return emit8(static_cast<uint8_t>(0x09 | (*rp << 4)));
        emit8(0xED);
        emit8(static_cast<uint8_t>((mnemonic == "adc" ? 0x4A : 0x42) | (*rp << 4)));
    }

    void encodeLd(const std::vector<Operand> &ops) {
        const std::string mnemonic = "ld";
        requireCount(ops, 2, mnemonic);
        const Operand &dst = ops[0];
        const Operand &src = ops[1];
        auto dstName = bareReg(dst);
        auto srcName = bareReg(src);
        auto dstMem = memReg(dst);
        auto srcMem = memReg(src);

        // LD A,I / A,R / I,A / R,A
        if (dstName && srcName && (*dstName == "i" || *dstName == "r") && *srcName == "a") {
            emit8(0xED);
            return emit8(*dstName == "i" ? 0x47 : 0x4F);
        }
        if (dstName && srcName && *dstName == "a" && (*srcName == "i" || *srcName == "r")) {
            emit8(0xED);
            return emit8(*srcName == "i" ? 0x57 : 0x5F);
        }
        // LD A,(BC)/(DE) and LD (BC)/(DE),A
        if (srcMem && (*srcMem == "bc" || *srcMem == "de")) {
            if (!dstName || *dstName != "a") fail("'ld' loads through [" + *srcMem + "] only into a");
            return emit8(*srcMem == "bc" ? 0x0A : 0x1A);
        }
        if (dstMem && (*dstMem == "bc" || *dstMem == "de")) {
            if (!srcName || *srcName != "a") fail("'ld' stores through [" + *dstMem + "] only from a");
            return emit8(*dstMem == "bc" ? 0x02 : 0x12);
        }
        if ((srcMem && *srcMem != "hl" && *srcMem != "ix" && *srcMem != "iy") ||
            (dstMem && *dstMem != "hl" && *dstMem != "ix" && *dstMem != "iy")) {
            fail("'ld' can't address memory through [" + (srcMem ? *srcMem : *dstMem) + "]");
        }
        // 16-bit: LD SP,HL/IX/IY
        if (dstName && *dstName == "sp" && srcName && (*srcName == "hl" || *srcName == "ix" || *srcName == "iy")) {
            if (*srcName != "hl") emit8(indexPrefix(*srcName));
            return emit8(0xF9);
        }
        auto dstR8 = asR8(dst);
        auto srcR8 = asR8(src);
        // LD r,r'
        if (dstR8 && srcR8) {
            if (dstR8->isMemHL && srcR8->isMemHL) fail("'ld m,m' isn't valid - that opcode (0x76) is HALT, not a move");
            uint8_t prefix = combinePrefix(*dstR8, *srcR8, mnemonic);
            emitPrefix(prefix);
            emit8(static_cast<uint8_t>(0x40 | (dstR8->code << 3) | srcR8->code));
            if (dstR8->hasDisp) emitDisp(dstR8->disp, mnemonic);
            if (srcR8->hasDisp) emitDisp(srcR8->disp, mnemonic);
            return;
        }
        // LD A,(nn) / LD (nn),A
        bool srcAbs = src.isMemory && !srcR8 && !srcMem;
        bool dstAbs = dst.isMemory && !dstR8 && !dstMem;
        if (dstName && *dstName == "a" && srcAbs) {
            emit8(0x3A);
            return emit16(src.expr, mnemonic, Range::Address);
        }
        if (dstAbs && srcName && *srcName == "a") {
            emit8(0x32);
            return emit16(dst.expr, mnemonic, Range::Address);
        }
        // LD r,n / LD (HL),n / LD (IX+d),n / LD ixh,n
        if (dstR8 && !src.isMemory && !srcName) {
            requireValue(src, mnemonic, "an 8-bit value");
            emitPrefix(dstR8->prefix);
            emit8(static_cast<uint8_t>(0x06 | (dstR8->code << 3)));
            if (dstR8->hasDisp) emitDisp(dstR8->disp, mnemonic);
            return emitImm8(src.expr, mnemonic);
        }
        // 16-bit pairs.
        auto isPair = [](const std::optional<std::string> &n) {
            return n && (*n == "bc" || *n == "de" || *n == "hl" || *n == "sp" || *n == "ix" || *n == "iy");
        };
        if (isPair(dstName) && srcAbs) {
            if (*dstName == "hl") {
                emit8(0x2A);
            } else if (*dstName == "ix" || *dstName == "iy") {
                emit8(indexPrefix(*dstName));
                emit8(0x2A);
            } else {
                emit8(0xED);
                emit8(static_cast<uint8_t>(0x4B | (*pairField(*dstName, {"bc", "de", "hl", "sp"}) << 4)));
            }
            return emit16(src.expr, mnemonic, Range::Address);
        }
        if (dstAbs && isPair(srcName)) {
            if (*srcName == "hl") {
                emit8(0x22);
            } else if (*srcName == "ix" || *srcName == "iy") {
                emit8(indexPrefix(*srcName));
                emit8(0x22);
            } else {
                emit8(0xED);
                emit8(static_cast<uint8_t>(0x43 | (*pairField(*srcName, {"bc", "de", "hl", "sp"}) << 4)));
            }
            return emit16(dst.expr, mnemonic, Range::Address);
        }
        if (isPair(dstName) && !src.isMemory && !srcName) {
            requireValue(src, mnemonic, "a 16-bit value");
            if (*dstName == "ix" || *dstName == "iy") {
                emit8(indexPrefix(*dstName));
                emit8(0x21);
            } else {
                emit8(static_cast<uint8_t>(0x01 | (*pairField(*dstName, {"bc", "de", "hl", "sp"}) << 4)));
            }
            return emit16(src.expr, mnemonic, Range::Data);
        }
        if (dstAbs && !srcName) fail("'ld' can't store a value straight to [nn] - load it into a register first");
        if (dstAbs || srcAbs) {
            fail("'ld' moves between a register and [nn] only with a, hl, bc, de, sp, ix or iy");
        }
        if (dstName && srcName) fail("'ld' can't move " + *srcName + " into " + *dstName);
        fail("'ld' has no form with these operands");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::unordered_set<std::string> ramLabels_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t ramBase_ = 0;
    uint32_t ramCursor_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kZ180CoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    obj.dataSize = a.ramSize();
    for (const auto &kv : a.labels()) {
        if (a.isRamLabel(kv.first)) {
            obj.symbols.push_back({kv.first, kv.second, /*isDefined=*/true, /*isData=*/true});
        } else {
            obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
        }
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    // Every relocation's target symbol needs a symbol-table entry too, including the pseudo-symbol "..".
    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, kZ180RelocAbs16});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.cpp's writeDebugMap(), which this
// mirrors). `symbols` is the exact (label, isFunc) list Z180Codegen.cpp's debugSymbols_ collects.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                          const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_" - see label()
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleZ180(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

ObjectFile assembleZ180Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assembleZ180DebugMap(const std::string &asmText, const std::string &sourcePath,
                                const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
