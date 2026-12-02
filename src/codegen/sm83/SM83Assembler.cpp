#include "SM83Assembler.h"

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

// `msg` without the "SM83Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("SM83Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

std::string hex(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 - identical shape to Z80Assembler.cpp's own
// parser, since this project's assembly dialects all share one grammar. ----------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// `isMemory` records the brackets: `[expr]` is a memory reference.
struct Operand {
    bool isMemory = false;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, RamBase, Ram, Db, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::vector<std::vector<Syllable>> exprList;
    std::string mnemonic;
    std::vector<Operand> operands;
    int srcLine = 0;
    std::string text;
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

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->memRef() || ctx->farAddr() || ctx->pairHi || ctx->size || ctx->segOuter || ctx->segInner ||
        ctx->expr() == nullptr) {
        fail("operand '" + ctx->getText() + "' isn't an SM83 operand form");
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
    if (ctx->PARALLEL() || ctx->predicate()) fail("'||' and '[predicate]' prefixes aren't part of the SM83 dialect");

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    line.text = input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(), stmt->getStop()->getStopIndex()));
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        fail("'='-style equates aren't part of this target's dialect - every SM83 pseudo-register here is a plain "
             "memory label (see SM83Codegen.h), never a fixed compile-time equate");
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

// Every name SM83 gives a register or register pair. No I/R, no IX/IY (or their halves), no
// alternate-AF spelling - see SM83Assembler.h's header comment. `hli`/`hld` are pseudo-registers
// valid only bracketed, as the memory side of `ld a,[hli]`/`ld [hld],a` etc.
bool isRegisterName(const std::string &name) {
    static const std::unordered_set<std::string> names = {"a",  "b",   "c",  "d",  "e",  "h",  "l",
                                                            "m",  "f",   "hl", "bc", "de", "sp", "af",
                                                            "hli", "hld"};
    return names.count(name) != 0;
}

std::optional<std::string> asBareIdent(const std::vector<Syllable> &expr) {
    if (expr.size() != 1) return std::nullopt;
    const Syllable &s = expr[0];
    if (s.sign != 0 || s.kind != SylKind::Symbol) return std::nullopt;
    return toLower(s.text);
}

std::optional<std::string> bareReg(const Operand &op) {
    if (op.isMemory) return std::nullopt;
    auto name = asBareIdent(op.expr);
    if (!name || !isRegisterName(*name)) return std::nullopt;
    return name;
}

std::optional<std::string> memReg(const Operand &op) {
    if (!op.isMemory) return std::nullopt;
    auto name = asBareIdent(op.expr);
    if (!name || !isRegisterName(*name)) return std::nullopt;
    return name;
}

// `sp+e`/`sp-e` (only valid as `ld hl, sp+e`'s source): a bare `sp` followed by an explicit sign
// and a displacement expression. Not a memory operand.
std::optional<std::vector<Syllable>> spDisp(const Operand &op) {
    if (op.isMemory || op.expr.empty()) return std::nullopt;
    const Syllable &base = op.expr[0];
    if (base.sign != 0 || base.kind != SylKind::Symbol || toLower(base.text) != "sp") return std::nullopt;
    std::vector<Syllable> disp(op.expr.begin() + 1, op.expr.end());
    if (disp.empty()) return std::nullopt;  // bare `sp` - let the ordinary register path handle it
    if (disp[0].sign == 0) fail("'sp + ...'/'sp - ...' needs an explicit '+' or '-' before the displacement");
    return disp;
}

// An 8-bit register-field operand: b c d e h l (hl) a. `code` is the 3-bit field. No index
// prefixes or halves exist on SM83.
struct R8 {
    uint8_t code = 0;
    bool isMemHL = false;
};

std::optional<R8> asR8(const Operand &op) {
    R8 r;
    if (auto name = bareReg(op)) {
        static const std::unordered_map<std::string, uint8_t> plain = {
            {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"m", 6}, {"a", 7}};
        if (auto it = plain.find(*name); it != plain.end()) {
            r.code = it->second;
            r.isMemHL = r.code == 6;
            return r;
        }
        return std::nullopt;
    }
    if (auto name = memReg(op); name && *name == "hl") {
        r.code = 6;
        r.isMemHL = true;
        return r;
    }
    return std::nullopt;
}

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
};

// Mnemonics of SM83's relatives, or SM83's own undocumented-opcode-adjacent spellings, that this
// chip doesn't have - a helpful pointer instead of a plain "unknown instruction".
const std::unordered_map<std::string, std::string> &foreignMnemonics() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        const char *i8080[] = {"mov",  "mvi", "lxi", "lda", "sta", "lhld", "shld", "ldax", "stax", "inr",
                               "dcr",  "inx", "dcx", "dad", "adi", "aci",  "sui",  "sbi",  "ani",  "xri",
                               "ori",  "cma", "stc", "cmc", "ral", "rar",  "ana",  "xra",  "ora",  "sbb",
                               "cmp",  "jmp", "jnz", "jz",  "jnc", "jc",   "jpo",  "jpe",  "jm",   "cnz",
                               "cz",   "cnc", "cc",  "cpo", "cpe", "cm",   "rnz",  "rz",   "rnc",  "rc",
                               "rpo",  "rpe", "rp",  "rm",  "pchl", "sphl", "xchg", "xthl", "hlt"};
        for (const char *m : i8080) t[m] = "it's an Intel 8080 mnemonic; this target uses SM83's own mnemonics";
        for (const char *m : {"exx", "ex", "djnz", "in", "out", "neg", "rld", "rrd", "retn", "im", "indexed",
                              "ldi", "ldir", "ldd", "lddr", "cpi", "cpir", "cpd", "cpdr", "ini", "inir", "ind",
                              "indr", "outi", "otir", "outd", "otdr", "sll", "sl1", "in0", "out0", "mlt",
                              "tst", "slp"}) {
            t[m] = "it's a Z80 instruction SM83 doesn't have - see SM83Assembler.h's own header comment for the "
                   "full list of what the Game Boy's CPU drops relative to the Z80";
        }
        for (const char *m : {"ix", "iy", "ixh", "ixl", "iyh", "iyl"}) {
            t[m] = "SM83 has no index registers - the Game Boy's CPU is a cut-down Z80 variant without IX/IY";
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
                    fail("'ram' storage runs past the end of the SM83's 64KB address space");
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

    // --- expressions (identical to Z80Assembler.cpp's own - see its header comment) --------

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

    static void rejectParenthesizedOperand(const Operand &op, const std::string &mnemonic) {
        if (!op.isMemory && op.expr.size() == 1 && op.expr[0].kind == SylKind::Group && op.expr[0].sign == 0) {
            fail("'" + mnemonic + "': a whole operand in parentheses isn't this dialect's memory syntax - memory "
                 "operands are written in brackets, e.g. [hl] or [label]; drop the parentheses for a value");
        }
    }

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
            fail("address " + hex(orgBase_ + offset_) + " is past the end of the SM83's 64KB address space");
        }
        bytes_.push_back(b);
        offset_ += 1;
    }

    static bool fitsByte(uint32_t v) {
        auto s = static_cast<int32_t>(v);
        return s >= -128 && s <= 255;
    }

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

    // A signed-byte displacement (ADD SP,e / LD HL,SP+e's `e`, STOP's reserved byte handled
    // separately): -128..127.
    void emitSignedDisp(const std::vector<Syllable> &e, const std::string &mnemonic) {
        uint32_t v = constant(e, mnemonic, "displacement");
        auto s = static_cast<int32_t>(v);
        if (stage_ == 2 && (s < -128 || s > 127)) {
            fail("'" + mnemonic + "': displacement " + std::to_string(s) + " is out of range (-128..127)");
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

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
                     " is outside the SM83's 64KB address space (0x0000-0xffff)");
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

    // JR's signed displacement from the next instruction (this one is two bytes long).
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

    static std::optional<uint8_t> pairField(const std::string &name, const std::vector<std::string> &order) {
        auto it = std::find(order.begin(), order.end(), name);
        if (it == order.end()) return std::nullopt;
        return static_cast<uint8_t>(it - order.begin());
    }

    void emitR8Op(const R8 &r, uint8_t base, int shift) { emit8(static_cast<uint8_t>(base | (r.code << shift))); }

    // The 8-bit ALU group: ADD/ADC/SUB/SBC/AND/XOR/OR/CP with source r, n or [hl]. `alu` is the
    // 3-bit operation field.
    void emitAlu(uint8_t alu, const Operand &src, const std::string &mnemonic) {
        if (auto r = asR8(src)) {
            emitR8Op(*r, static_cast<uint8_t>(0x80 | (alu << 3)), 0);
            return;
        }
        if (auto name = bareReg(src)) fail("'" + mnemonic + "': '" + *name + "' isn't an 8-bit operand it accepts");
        if (src.isMemory) fail("'" + mnemonic + "' reads memory only through [hl]");
        requireValue(src, mnemonic, "an 8-bit value");
        emit8(static_cast<uint8_t>(0xC6 | (alu << 3)));
        emitImm8(src.expr, mnemonic);
    }

    // The CB-prefixed rotate/shift/SWAP group and BIT/SET/RES.
    void emitCB(const R8 &r, uint8_t op) {
        emit8(0xCB);
        emit8(static_cast<uint8_t>(op | r.code));
    }

    std::optional<uint8_t> condition(const Operand &op) {
        static const std::vector<std::string> all = {"nz", "z", "nc", "c"};
        if (op.isMemory) return std::nullopt;
        auto name = asBareIdent(op.expr);
        if (!name) return std::nullopt;
        auto it = std::find(all.begin(), all.end(), *name);
        if (it == all.end()) return std::nullopt;
        return static_cast<uint8_t>(it - all.begin());
    }

    uint8_t requireCondition(const Operand &op, const std::string &mnemonic) {
        if (auto cc = condition(op)) return *cc;
        std::string text = op.expr.size() == 1 && op.expr[0].kind == SylKind::Symbol ? op.expr[0].text : "operand";
        fail("'" + text + "' isn't an SM83 condition for '" + mnemonic + "' (nz, z, nc, c - SM83 has no "
             "po/pe/p/m condition, since its F register has only Z, N, H and C)");
    }

    // --- instructions -----------------------------------------------

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        if (auto bad = foreignMnemonics().find(mnemonic); bad != foreignMnemonics().end()) {
            fail("'" + mnemonic + "' isn't an SM83 instruction - " + bad->second);
        }
        static const std::unordered_map<std::string, std::vector<uint8_t>> implied = {
            {"nop", {0x00}},  {"stop", {0x10, 0x00}}, {"halt", {0x76}}, {"di", {0xF3}},  {"ei", {0xFB}},
            {"daa", {0x27}},  {"cpl", {0x2F}},        {"ccf", {0x3F}},  {"scf", {0x37}}, {"rlca", {0x07}},
            {"rrca", {0x0F}}, {"rla", {0x17}},        {"rra", {0x1F}},  {"reti", {0xD9}},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            for (uint8_t b : it->second) emit8(b);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> aluOps = {
            {"add", 0}, {"adc", 1}, {"sub", 2}, {"sbc", 3}, {"and", 4}, {"xor", 5}, {"or", 6}, {"cp", 7}};
        static const std::unordered_map<std::string, uint8_t> shiftOps = {
            {"rlc", 0x00}, {"rrc", 0x08}, {"rl", 0x10},  {"rr", 0x18},
            {"sla", 0x20}, {"sra", 0x28}, {"swap", 0x30}, {"srl", 0x38}};
        static const std::unordered_map<std::string, uint8_t> bitOps = {{"bit", 0x40}, {"res", 0x80}, {"set", 0xC0}};

        if (mnemonic == "ld") return encodeLd(ops);
        if (mnemonic == "ldh") return encodeLdh(ops);
        if (mnemonic == "push" || mnemonic == "pop") {
            requireCount(ops, 1, mnemonic);
            auto name = bareReg(ops[0]);
            uint8_t base = mnemonic == "push" ? 0xC5 : 0xC1;
            auto rp = name ? pairField(*name, {"bc", "de", "hl", "af"}) : std::nullopt;
            if (!rp) badOperands(mnemonic, "bc, de, hl, af");
            emit8(static_cast<uint8_t>(base | (*rp << 4)));
            return;
        }
        if (mnemonic == "inc" || mnemonic == "dec") {
            requireCount(ops, 1, mnemonic);
            bool inc = mnemonic == "inc";
            if (auto name = bareReg(ops[0])) {
                if (auto rp = pairField(*name, {"bc", "de", "hl", "sp"})) {
                    return emit8(static_cast<uint8_t>((inc ? 0x03 : 0x0B) | (*rp << 4)));
                }
            }
            auto r = asR8(ops[0]);
            if (!r) badOperands(mnemonic, "r, [hl], bc, de, hl, sp");
            return emitR8Op(*r, inc ? 0x04 : 0x05, 3);
        }
        if (auto it = aluOps.find(mnemonic); it != aluOps.end()) {
            uint8_t alu = it->second;
            bool takesA = alu == 0 || alu == 1 || alu == 3;
            if (takesA) {
                if (ops.size() == 2) {
                    auto dst = bareReg(ops[0]);
                    if (dst && *dst == "hl" && mnemonic == "add") return encodeHlArith(ops[1]);
                    if (dst && *dst == "sp" && mnemonic == "add") {
                        emit8(0xE8);
                        return emitSignedDisp(ops[1].expr, mnemonic);
                    }
                    if (!dst || *dst != "a") {
                        fail("'" + mnemonic + "' needs 'a'" + std::string(mnemonic == "add" ? ", 'hl' or 'sp'" : "") +
                             " as its first operand");
                    }
                    return emitAlu(alu, ops[1], mnemonic);
                }
                fail("'" + mnemonic + "' takes 2 operands ('" + mnemonic + " a, s'), not " + std::to_string(ops.size()));
            }
            if (ops.size() == 2) {
                fail("'" + mnemonic + "' takes 1 operand - this dialect writes '" + mnemonic + " s', with 'a' implied");
            }
            requireCount(ops, 1, mnemonic);
            return emitAlu(alu, ops[0], mnemonic);
        }
        if (auto it = shiftOps.find(mnemonic); it != shiftOps.end()) {
            requireCount(ops, 1, mnemonic);
            auto r = asR8(ops[0]);
            if (!r) badOperands(mnemonic, "r, [hl]");
            return emitCB(*r, it->second);
        }
        if (auto it = bitOps.find(mnemonic); it != bitOps.end()) {
            requireCount(ops, 2, mnemonic);
            requireValue(ops[0], mnemonic, "a bit number (0-7)");
            uint32_t bit = constant(ops[0].expr, mnemonic, "bit number");
            if (stage_ == 2 && bit > 7) {
                fail("'" + mnemonic + "': bit " + std::to_string(static_cast<int32_t>(bit)) + " is out of range (0-7)");
            }
            auto r = asR8(ops[1]);
            if (!r) badOperands(mnemonic, "b, r / b, [hl]");
            return emitCB(*r, static_cast<uint8_t>(it->second | ((bit & 7) << 3)));
        }
        if (mnemonic == "jp") {
            if (ops.size() == 1) {
                if (auto m = memReg(ops[0])) {
                    if (*m == "hl") return emit8(0xE9);
                    fail("'jp [" + *m + "]' doesn't exist - only 'jp [hl]' jumps through a register");
                }
                if (ops[0].isMemory) fail("'jp' jumps to an address, not through memory - drop the brackets");
                requireValue(ops[0], mnemonic, "an address");
                emit8(0xC3);
                return emit16(ops[0].expr, mnemonic, Range::Address);
            }
            requireCount(ops, 2, mnemonic);
            uint8_t cc = requireCondition(ops[0], mnemonic);
            requireValue(ops[1], mnemonic, "an address");
            emit8(static_cast<uint8_t>(0xC2 | (cc << 3)));
            return emit16(ops[1].expr, mnemonic, Range::Address);
        }
        if (mnemonic == "call") {
            if (ops.size() == 2) {
                uint8_t cc = requireCondition(ops[0], mnemonic);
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
            return emit8(static_cast<uint8_t>(0xC0 | (requireCondition(ops[0], mnemonic) << 3)));
        }
        if (mnemonic == "jr") {
            if (ops.size() == 2) {
                uint8_t cc = requireCondition(ops[0], mnemonic);
                emit8(static_cast<uint8_t>(0x20 | (cc << 3)));
                return emitRelative(ops[1], mnemonic);
            }
            requireCount(ops, 1, mnemonic);
            emit8(0x18);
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
        fail("unknown instruction '" + mnemonic + "'");
    }

    // ADD HL,ss (bc/de/hl/sp) - the only 16-bit register-pair arithmetic SM83 has; there's no
    // ADC/SBC HL,ss (those are ED-prefixed on the Z80, and SM83 has no ED prefix at all).
    void encodeHlArith(const Operand &src) {
        auto name = bareReg(src);
        auto rp = name ? pairField(*name, {"bc", "de", "hl", "sp"}) : std::nullopt;
        if (!rp) fail("'add hl' adds only bc, de, hl or sp");
        emit8(static_cast<uint8_t>(0x09 | (*rp << 4)));
    }

    // `ldh a, [n]` / `ldh [n], a` (0xF0/0xE0) and `ldh a, [c]` / `ldh [c], a` (0xF2/0xE2).
    void encodeLdh(const std::vector<Operand> &ops) {
        const std::string mnemonic = "ldh";
        requireCount(ops, 2, mnemonic);
        auto dstName = bareReg(ops[0]);
        auto srcName = bareReg(ops[1]);
        bool dstIsA = dstName && *dstName == "a";
        bool srcIsA = srcName && *srcName == "a";
        if (dstIsA && !srcIsA) {
            if (auto m = memReg(ops[1]); m && *m == "c") return emit8(0xF2);
            if (ops[1].isMemory && !memReg(ops[1])) {
                emit8(0xF0);
                return emitImm8(ops[1].expr, mnemonic);
            }
            badOperands(mnemonic, "a, [n] / a, [c]");
        }
        if (srcIsA && !dstIsA) {
            if (auto m = memReg(ops[0]); m && *m == "c") return emit8(0xE2);
            if (ops[0].isMemory && !memReg(ops[0])) {
                emit8(0xE0);
                return emitImm8(ops[0].expr, mnemonic);
            }
            badOperands(mnemonic, "[n], a / [c], a");
        }
        badOperands(mnemonic, "a, [n] / [n], a / a, [c] / [c], a - exactly one side must be 'a'");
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

        // LD A,[BC]/[DE] and LD [BC]/[DE],A
        if (srcMem && (*srcMem == "bc" || *srcMem == "de")) {
            if (!dstName || *dstName != "a") fail("'ld' loads through [" + *srcMem + "] only into a");
            return emit8(*srcMem == "bc" ? 0x0A : 0x1A);
        }
        if (dstMem && (*dstMem == "bc" || *dstMem == "de")) {
            if (!srcName || *srcName != "a") fail("'ld' stores through [" + *dstMem + "] only from a");
            return emit8(*dstMem == "bc" ? 0x02 : 0x12);
        }
        // LD A,[HL+]/[HL-] and LD [HL+]/[HL-],A - this chip's own auto-increment/decrement forms.
        if (srcMem && (*srcMem == "hli" || *srcMem == "hld")) {
            if (!dstName || *dstName != "a") fail("'ld' loads through [" + *srcMem + "] only into a");
            return emit8(*srcMem == "hli" ? 0x2A : 0x3A);
        }
        if (dstMem && (*dstMem == "hli" || *dstMem == "hld")) {
            if (!srcName || *srcName != "a") fail("'ld' stores through [" + *dstMem + "] only from a");
            return emit8(*dstMem == "hli" ? 0x22 : 0x32);
        }
        if ((srcMem && *srcMem != "hl") || (dstMem && *dstMem != "hl")) {
            fail("'ld' can't address memory through [" + (srcMem ? *srcMem : *dstMem) +
                 "] - only [bc], [de], [hl], [hli], [hld] and [c]/[n] (via 'ldh') address memory on this chip");
        }
        // LD [nn],SP - the one direct register-pair<->memory form other than A's; there's no
        // reverse (LD SP,[nn] doesn't exist).
        if (dst.isMemory && !dstMem && !asR8(dst) && srcName && *srcName == "sp") {
            emit8(0x08);
            return emit16(dst.expr, mnemonic, Range::Address);
        }
        if (src.isMemory && !srcMem && !asR8(src) && dstName && *dstName == "sp") {
            fail("'ld sp, [nn]' doesn't exist on this chip - only 'ld [nn], sp' (store) does");
        }
        // LD HL,SP+e / LD HL,SP-e
        if (dstName && *dstName == "hl") {
            if (auto disp = spDisp(src)) {
                emit8(0xF8);
                return emitSignedDisp(*disp, mnemonic);
            }
        }
        // LD SP,HL
        if (dstName && *dstName == "sp" && srcName && *srcName == "hl") return emit8(0xF9);

        auto dstR8 = asR8(dst);
        auto srcR8 = asR8(src);
        if (dstR8 && srcR8) {
            if (dstR8->isMemHL && srcR8->isMemHL) fail("'ld m,m' isn't valid - that opcode (0x76) is HALT, not a move");
            return emit8(static_cast<uint8_t>(0x40 | (dstR8->code << 3) | srcR8->code));
        }
        // LD A,[nn] / LD [nn],A - direct (unprefixed) 3-byte forms; SM83 has no equivalent for
        // any other register or pair (see SM83Assembler.h's header comment).
        bool srcAbs = src.isMemory && !srcR8 && !srcMem;
        bool dstAbs = dst.isMemory && !dstR8 && !dstMem;
        if (dstName && *dstName == "a" && srcAbs) {
            emit8(0xFA);
            return emit16(src.expr, mnemonic, Range::Address);
        }
        if (dstAbs && srcName && *srcName == "a") {
            emit8(0xEA);
            return emit16(dst.expr, mnemonic, Range::Address);
        }
        // LD r,n / LD [hl],n
        if (dstR8 && !src.isMemory && !srcName) {
            requireValue(src, mnemonic, "an 8-bit value");
            emit8(static_cast<uint8_t>(0x06 | (dstR8->code << 3)));
            return emitImm8(src.expr, mnemonic);
        }
        // LD rr,nn
        if (dstName && !src.isMemory && !srcName) {
            if (auto rp = pairField(*dstName, {"bc", "de", "hl", "sp"})) {
                requireValue(src, mnemonic, "a 16-bit value");
                emit8(static_cast<uint8_t>(0x01 | (*rp << 4)));
                return emit16(src.expr, mnemonic, Range::Data);
            }
        }
        if (dstAbs && !srcName) fail("'ld' can't store a value straight to [nn] - load it into a register first");
        if (dstAbs || srcAbs) {
            fail("'ld' moves between a register and [nn] only with a (3-byte direct form) or sp (store-only, "
                 "'ld [nn], sp')");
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

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kSM83CoffMachine;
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

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, kSM83RelocAbs16});
    }
    return obj;
}

std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                          const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleSM83(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

ObjectFile assembleSM83Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assembleSM83DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
