#include "AVRAssembler.h"

#include <algorithm>
#include <sstream>
#include <cctype>
#include <cstdint>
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

// `msg` without the "AVRAssembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("AVRAssembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// --- Parsing, via the one shared grammar/rccasm/RccAsm.g4 -----------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// One operand, classified from the syllables of a bare expression - see AVRAssembler.h for the
// spelling of each kind. `expr` is the displacement (Disp), the immediate value (Imm) or the
// target/address (Label).
struct Operand {
    enum Kind { Reg, RegDeferred, AutoDec, AutoInc, Disp, Imm, Label } kind = Label;
    int reg = -1;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Ram, Instr, DebugLine } kind = None;
    int debugLine = 0;  // DebugLine
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Ram (1, the byte count)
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

// r0-r31: every AVR GPR, addressed only by number in this dialect - Y (r28:r29) is
// AVRCodegen.cpp's own frame pointer, X (r26:r27) and Z (r30:r31) its address-scratch pairs, all
// spelled out as plain registers rather than named aliases. Returns -1 if `name` isn't one.
int regNumber(const std::string &lower) {
    if (lower.size() < 2 || lower[0] != 'r') return -1;
    for (size_t i = 1; i < lower.size(); i++) {
        if (!std::isdigit(static_cast<unsigned char>(lower[i]))) return -1;
    }
    int n = std::stoi(lower.substr(1));
    return (n >= 0 && n <= 31) ? n : -1;
}

// A syllable that is exactly one unsigned register name.
int bareReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Symbol) return -1;
    return regNumber(toLower(s.text));
}

// A parenthesized register, `(rN)`, ignoring the group's own sign.
int groupReg(const Syllable &s) {
    if (s.kind != SylKind::Group || s.group.size() != 1) return -1;
    return bareReg(s.group[0]);
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed operands aren't part of this target's dialect (see AVRAssembler.h)");
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;

    if (syls.size() == 1) {
        if (int r = bareReg(syls[0]); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
        if (int r = groupReg(syls[0]); r >= 0 && syls[0].sign != '+') {
            if (r != 26 && r != 28 && r != 30) {
                fail("only X (r26), Y (r28) or Z (r30) can be used for indirect addressing");
            }
            op.kind = syls[0].sign == '-' ? Operand::AutoDec : Operand::RegDeferred;
            op.reg = r;
            return op;
        }
    }
    if (syls.size() == 2 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol && toLower(syls[0].text) == "ai") {
        if (int r = groupReg(syls[1]); r >= 0 && syls[1].sign == 0) {
            if (r != 26 && r != 28 && r != 30) {
                fail("only X (r26), Y (r28) or Z (r30) can be used for indirect addressing");
            }
            op.kind = Operand::AutoInc;
            op.reg = r;
            return op;
        }
    }
    if (syls.size() >= 2 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol && toLower(syls[0].text) == "imm") {
        op.kind = Operand::Imm;
        op.expr.assign(syls.begin() + 1, syls.end());
        return op;
    }
    if (syls.size() >= 2) {
        const Syllable &last = syls.back();
        if (int r = groupReg(last); r >= 0 && last.sign == 0) {
            if (r != 28 && r != 30) fail("only Y (r28) or Z (r30) support a displacement");
            op.kind = Operand::Disp;
            op.reg = r;
            op.expr.assign(syls.begin(), syls.end() - 1);
            return op;
        }
    }
    op.kind = Operand::Label;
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

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    line.text = input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(), stmt->getStop()->getStopIndex()));
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        line.exprList.push_back(exprToSyllables(assign->rhs));
        return line;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) fail("'times' isn't part of this target's dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "ram") {
        line.kind = Line::Ram;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("'ram' needs exactly one operand (a byte count)");
        }
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address,
    // N) for the debug map.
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

// One pending fixup, turned into an ObjRelocation once assembly is done - `offset` into
// `bytes()`, `symbolName` the unresolved reference (or ".."/"..d" for a same-file/same-object
// base shift - see AVRAssembler.h).
struct Relocation {
    uint32_t offset;
    std::string symbolName;
    uint16_t kind;
};

// --- Two-pass assembly ----------------------------------------------------
class Assembler {
   public:
    // `allowExternal` is object mode (see AVRAssembler.h); `dataCursor_`'s starting point differs
    // only so a non-object assembly's `lds`/`sts` operands come out as real, final SRAM addresses
    // with no linker step to add the base in - object mode leaves that to the linker, same as
    // every relocatable `..`-style reference here.
    explicit Assembler(bool allowExternal)
        : allowExternal_(allowExternal), dataCursorStart_(allowExternal ? 0 : kAVRSramBaseAddress) {}

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N"
    // pseudo-op (see Line::DebugLine), in program order - which is also
    // address order, same as Pdp7Assembler.cpp's own debugLines().
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    uint32_t dataSize() const { return dataCursor_ - dataCursorStart_; }
    const std::unordered_map<std::string, uint32_t> &dataLabels() const { return dataLabels_; }
    uint32_t dataBase() const { return dataCursorStart_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        dataCursor_ = dataCursorStart_;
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
        if (line.kind != Line::Ram) {
            for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        }
        switch (line.kind) {
            case Line::None: return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Ram: {
                uint32_t count = evalExpr(line.exprList.at(0));
                for (const auto &lbl : line.labels) dataLabels_[lbl] = dataCursor_;
                dataCursor_ += count;
                return;
            }
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                // No byte emitted, `offset_` untouched - this marker just
                // attributes whatever address the NEXT real instruction
                // lands at to a source line, same as a label would.
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress);
            if (wasExternal && externalName) *externalName = syl.text;
            if (wasLocalAddress && needsBaseShift) *needsBaseShift = true;
            if (syl.sign == '-') {
                total -= v;
            } else {
                total += v;
            }
        }
        return total;
    }

    static uint32_t parseNumber(const std::string &t) {
        if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
            return static_cast<uint32_t>(std::stoul(t.substr(2), nullptr, 16));
        }
        return static_cast<uint32_t>(std::stoul(t));
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group);
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && wasLocalAddress) *wasLocalAddress = true;
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_) {
                if (wasExternal) *wasExternal = true;
                return 0;
            }
            fail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    // Data-space (SRAM) counterpart of evalExpr()/resolveSyllable(), resolving against
    // `dataLabels_` - used only by `lds`/`sts`'s absolute operand. A label this file itself
    // `ram`-declared resolves locally and still needs "..d" added at link time (this object's own
    // data-space base - see AVRAssembler.h); a label this file never declared is an `extern`
    // global truly defined in another object, deferred (in object mode) as a plain by-name
    // relocation the same way evalExpr()'s code-space symbols already are - the linker resolves
    // it to that other object's own already-absolute data address (GenericLinker::merge()'s own
    // `resolvedAddr()` for an `isData` symbol).
    uint32_t evalDataExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                          bool *needsBaseShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocal = false;
            uint32_t v = resolveDataSyllable(syl, &wasExternal, &wasLocal);
            if (wasExternal && externalName) *externalName = syl.text;
            if (wasLocal && needsBaseShift) *needsBaseShift = true;
            total = (syl.sign == '-') ? total - v : total + v;
        }
        return total;
    }

    uint32_t resolveDataSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocal) {
        if (syl.kind == SylKind::Group) return evalDataExpr(syl.group);
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        auto it = dataLabels_.find(syl.text);
        if (it != dataLabels_.end()) {
            if (allowExternal_ && wasLocal) *wasLocal = true;
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_) {
                if (wasExternal) *wasExternal = true;
                return 0;
            }
            fail("internal: '" + syl.text +
                 "' has no SRAM address - a 'ram' directive should have been emitted for it before any code "
                 "referencing it");
        }
        return 0;
    }

    // --- byte emission (AVR is little-endian) ---------------------------
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint16_t v) {
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // A plain instruction word with no relocatable field.
    void emitWord(uint16_t w) { emit16(w); }

    // `lds`/`sts`'s second word: always SRAM-space, relocated against "..d" in object mode (see
    // evalDataExpr()'s own comment).
    void emitDataAddress(const std::vector<Syllable> &expr, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalDataExpr(expr, &externalName, &needsBaseShift);
        if (stage_ == 2 && v > 0xFFFF) fail("'" + mnemonic + "': data address out of range 0..65535");
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..d", kAVRRelocAbs16});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kAVRRelocAbs16});
        }
        emit16(static_cast<uint16_t>(v));
    }

    // `call`/`jmp`: `1001 010k kkkk 11xk` then the low 16 bits of the 22-bit flash *word* address
    // (byte address / 2). Every target on the ATmega328P's 32 KB flash fits in those 16 bits, so
    // the first word's k21:16 bits are always zero. `kAVRRelocCallWord` halves the final linked
    // value itself, so the field this emits pre-link is the local word-offset-from-this-file's
    // org 0, i.e. exactly `v/2` - ordinary addition at link time then reproduces `(v + base)/2`
    // since every symbol here is word-aligned.
    void encodeLongJump(uint16_t opcode, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 1 || ops[0].kind != Operand::Label) usage(mnemonic);
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(ops[0].expr, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (v % 2 != 0) fail("'" + mnemonic + "': target must be word-aligned (an even byte address)");
            if (v >= kFlashBytes) {
                fail("'" + mnemonic + "': target " + hex(v) + " is outside the ATmega328P's 32 KB flash");
            }
        }
        emitWord(opcode);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..", kAVRRelocCallWord});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kAVRRelocCallWord});
        }
        emit16(static_cast<uint16_t>((v / 2) & 0xFFFF));
    }

    // `ldiw`/`ldiwc`: two real `ldi` words loading a relocatable 16-bit address into a register
    // pair (`lo`, `lo+1`) - the only way this dialect has to materialize a label's address as a
    // runtime value, since `ldi` itself only takes a plain byte. `ldiw` resolves against the
    // SRAM/data-space table (a `&global`/`&array[i]` value); `ldiwc` resolves against the plain
    // flash/code-space table at its plain *byte* address, un-halved - AVRCodegen.cpp's own
    // CallPtr runtime-halves it into a word address with `lsr`/`ror` just before `icall`.
    void encodeLdiw(const std::vector<Operand> &ops, bool codeSpace, const std::string &mnemonic) {
        if (ops.size() != 2 || ops[0].kind != Operand::Reg || ops[1].kind != Operand::Label) {
            fail("'" + mnemonic + "' takes a register and a label");
        }
        int lo = ops[0].reg;
        if (lo < 16 || lo > 30) fail("'" + mnemonic + "': register must be r16-r30");
        uint32_t v;
        uint32_t ldiwOffset = offset_;  // the first `ldi` word's own offset - see kAVRRelocLdiw16
        if (codeSpace) {
            std::string externalName;
            bool needsBaseShift = false;
            v = evalExpr(ops[1].expr, &externalName, &needsBaseShift);
            if (stage_ == 2 && allowExternal_) {
                if (needsBaseShift) relocations_.push_back({ldiwOffset, "..", kAVRRelocLdiw16});
                if (!externalName.empty()) relocations_.push_back({ldiwOffset, externalName, kAVRRelocLdiw16});
            }
        } else {
            std::string externalName;
            bool needsBaseShift = false;
            v = evalDataExpr(ops[1].expr, &externalName, &needsBaseShift);
            if (stage_ == 2 && allowExternal_) {
                if (needsBaseShift) relocations_.push_back({ldiwOffset, "..d", kAVRRelocLdiw16});
                if (!externalName.empty()) relocations_.push_back({ldiwOffset, externalName, kAVRRelocLdiw16});
            }
        }
        emitWord(static_cast<uint16_t>(
            0xE000 | (((v >> 4) & 0xF) << 8) | (((lo - 16) & 0xF) << 4) | (v & 0xF)));
        emitWord(static_cast<uint16_t>(
            0xE000 | ((((v >> 8) >> 4) & 0xF) << 8) | (((lo + 1 - 16) & 0xF) << 4) | ((v >> 8) & 0xF)));
    }

    static constexpr uint32_t kFlashBytes = 0x8000;

    static std::string hex(uint32_t v) {
        std::ostringstream o;
        o << "0x" << std::hex << v;
        return o.str();
    }

    // The operand syntax each mnemonic takes, for the "wrong operands" error.
    [[noreturn]] static void usage(const std::string &mnemonic) {
        static const std::unordered_map<std::string, std::string> syntax = {
            {"ld", "rd, ptr"}, {"st", "ptr, rr"}, {"ldd", "rd, q(ptr)"}, {"std", "q(ptr), rr"},
            {"lds", "rd, k"}, {"sts", "k, rr"}, {"in", "rd, A"}, {"out", "A, rr"},
            {"lpm", "[rd, (r30) | rd, ai (r30)]"}, {"brbs", "s, k"}, {"brbc", "s, k"},
            {"bset", "s"}, {"bclr", "s"},
        };
        auto it = syntax.find(mnemonic);
        fail("'" + mnemonic + "' takes '" + (it != syntax.end() ? it->second : "?") + "'");
    }
    [[noreturn]] static void usage(const std::string &mnemonic, const std::string &form) {
        fail("'" + mnemonic + "' takes '" + form + "'");
    }

    static int regOf(const Operand &op, const std::string &mnemonic, const std::string &form) {
        if (op.kind != Operand::Reg) usage(mnemonic, form);
        return op.reg;
    }

    // An immediate: an explicit `imm V`, or a bare number/equate. Range-checked against
    // [lo, hi] once every symbol is known (pass 2); returns the value as written, so a negative
    // byte immediate comes back negative and the caller masks it to its field width.
    int64_t immOf(const Operand &op, const std::string &mnemonic, const std::string &form, int64_t lo, int64_t hi,
                  const std::string &what) {
        if (op.kind != Operand::Imm && op.kind != Operand::Label) usage(mnemonic, form);
        int64_t v = static_cast<int32_t>(evalExpr(op.expr));
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail("'" + mnemonic + "': " + what + " out of range " + std::to_string(lo) + ".." + std::to_string(hi));
        }
        return stage_ == 2 ? v : 0;
    }

    // Two-register ALU op (`add`/`adc`/.../`mul`): `oooo ooRd dddd rrrr`.
    static uint16_t rrWord(uint16_t base, int d, int r) {
        return static_cast<uint16_t>(base | (((r >> 4) & 1) << 9) | (((d >> 4) & 1) << 8) | ((d & 0xF) << 4) |
                                       (r & 0xF));
    }
    // One-register op (`com`/`neg`/.../`push`/`pop`/`ld`/`st`): `oooo ooOd dddd oooo`.
    static uint16_t dWord(uint16_t base, int d) {
        return static_cast<uint16_t>(base | (((d >> 4) & 1) << 8) | ((d & 0xF) << 4));
    }

    void encodeRR(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 2) usage(mnemonic, "rd, rr");
        emitWord(rrWord(base, regOf(ops[0], mnemonic, "rd, rr"), regOf(ops[1], mnemonic, "rd, rr")));
    }
    // `lsl`/`rol`/`tst`/`clr`: `add`/`adc`/`and`/`eor` with the register as both operands.
    void encodeRRSame(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 1) usage(mnemonic, "rd");
        int d = regOf(ops[0], mnemonic, "rd");
        emitWord(rrWord(base, d, d));
    }
    void encodeD(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 1) usage(mnemonic, "rd");
        emitWord(dWord(base, regOf(ops[0], mnemonic, "rd")));
    }

    // `muls` (r16-r31, `0000 0010 dddd rrrr`) and `mulsu`/`fmul`/`fmuls`/`fmulsu` (r16-r23,
    // `0000 0011 Oddd Orrr`).
    void encodeSignedMul(uint16_t base, int hiReg, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 2) usage(mnemonic, "rd, rr");
        int d = regOf(ops[0], mnemonic, "rd, rr"), r = regOf(ops[1], mnemonic, "rd, rr");
        for (int x : {d, r}) {
            if (x < 16 || x > hiReg) {
                fail("'" + mnemonic + "': registers must be r16-r" + std::to_string(hiReg) + ", not 'r" +
                     std::to_string(x) + "'");
            }
        }
        int mask = hiReg == 31 ? 0xF : 0x7;
        emitWord(static_cast<uint16_t>(base | (((d - 16) & mask) << 4) | ((r - 16) & mask)));
    }

    // `ldi`/`cpi`/`subi`/`sbci`/`andi`/`ori` - d must be r16-r31 and K is a byte (-128..255):
    // `oooo KKKK dddd KKKK`.
    void encodeKD(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic, bool complement = false) {
        if (ops.size() != 2) usage(mnemonic, "rd, K");
        int d = regOf(ops[0], mnemonic, "rd, K");
        int64_t k = immOf(ops[1], mnemonic, "rd, K", -128, 255, "immediate");
        if (d < 16) fail("'" + mnemonic + "': register must be r16-r31, not 'r" + std::to_string(d) + "'");
        uint32_t kb = static_cast<uint32_t>(complement ? ~k : k) & 0xFF;
        emitWord(static_cast<uint16_t>(base | ((kb >> 4) << 8) | ((d - 16) << 4) | (kb & 0xF)));
    }

    // `adiw`/`sbiw` - d must be r24/r26/r28/r30 and K is 0-63: `1001 011o KKdd KKKK`.
    void encodeAdiw(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 2) usage(mnemonic, "rd, K");
        int d = regOf(ops[0], mnemonic, "rd, K");
        if (d != 24 && d != 26 && d != 28 && d != 30) {
            fail("'" + mnemonic + "': register must be r24, r26, r28 or r30, not 'r" + std::to_string(d) + "'");
        }
        uint32_t k = static_cast<uint32_t>(immOf(ops[1], mnemonic, "rd, K", 0, 63, "immediate"));
        int dd = (d - 24) >> 1;
        emitWord(static_cast<uint16_t>(base | (((k >> 4) & 0x3) << 6) | ((dd & 0x3) << 4) | (k & 0xF)));
    }

    // Splits a 6-bit LDD/STD displacement into its non-contiguous opcode positions:
    // `10q0 qq0d dddd 1qqq` - q5 alone at bit13, q4:q3 at bits11:10, q2:q0 at bits2:0.
    static uint16_t qBits(uint32_t q) {
        return static_cast<uint16_t>((((q >> 5) & 1) << 13) | (((q >> 3) & 3) << 10) | (q & 0x7));
    }

    static const char *pointerName(int reg) { return reg == 26 ? "X (r26)" : reg == 28 ? "Y (r28)" : "Z (r30)"; }

    // The manual leaves a load/store undefined when the data register is half of the pointer
    // pair that the same instruction post-increments or pre-decrements.
    static void checkPointerOverlap(const std::string &mnemonic, const Operand &a, int reg) {
        if ((a.kind == Operand::AutoInc || a.kind == Operand::AutoDec) && (reg == a.reg || reg == a.reg + 1)) {
            fail("'" + mnemonic + "' with r" + std::to_string(reg) + " through " + pointerName(a.reg) +
                 " with post-increment/pre-decrement is undefined (r" + std::to_string(reg) +
                 " is half of the pointer)");
        }
    }

    // The 16-bit base of `ld`/`ldd` (load) or `st`/`std` (store, +0x0200) for one addressing
    // operand; `displacement` selects `ldd`/`std`.
    uint16_t pointerBase(const std::string &mnemonic, const Operand &a, bool store, bool displacement) {
        uint16_t s = store ? 0x0200 : 0;
        if (displacement) {
            if (a.kind == Operand::RegDeferred) {
                fail("'" + mnemonic + "' needs a displacement from Y (r28) or Z (r30), e.g. '0(r28)'");
            }
            if (a.kind != Operand::Disp) usage(mnemonic);
            uint32_t q = static_cast<uint32_t>(immOfExpr(a.expr, mnemonic, 0, 63, "displacement"));
            return static_cast<uint16_t>(((a.reg == 28 ? 0x8008 : 0x8000) | s) | qBits(q));
        }
        switch (a.kind) {
            case Operand::RegDeferred:
                return static_cast<uint16_t>((a.reg == 26 ? 0x900C : a.reg == 28 ? 0x8008 : 0x8000) | s);
            case Operand::AutoInc: return static_cast<uint16_t>((a.reg == 26 ? 0x900D : a.reg == 28 ? 0x9009 : 0x9001) | s);
            case Operand::AutoDec: return static_cast<uint16_t>((a.reg == 26 ? 0x900E : a.reg == 28 ? 0x900A : 0x9002) | s);
            case Operand::Disp:
                fail("'" + mnemonic + "' takes no displacement - use '" + (store ? "std" : "ldd") + "'");
            default: fail("'" + mnemonic + "' needs an X/Y/Z pointer operand: (r26), ai (r26), -(r26), ...");
        }
    }

    int64_t immOfExpr(const std::vector<Syllable> &expr, const std::string &mnemonic, int64_t lo, int64_t hi,
                      const std::string &what) {
        int64_t v = static_cast<int32_t>(evalExpr(expr));
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail("'" + mnemonic + "': " + what + " out of range " + std::to_string(lo) + ".." + std::to_string(hi));
        }
        return stage_ == 2 ? v : 0;
    }

    // `ld`/`ldd`: `rd, ptr`; `st`/`std`: `ptr, rr` (real hardware operand order).
    void encodeLoadStore(const std::vector<Operand> &ops, const std::string &mnemonic, bool store, bool displacement) {
        if (ops.size() != 2) usage(mnemonic);
        const Operand &regOp = store ? ops[1] : ops[0];
        const Operand &a = store ? ops[0] : ops[1];
        if (regOp.kind != Operand::Reg) usage(mnemonic);
        uint16_t base = pointerBase(mnemonic, a, store, displacement);
        checkPointerOverlap(mnemonic, a, regOp.reg);
        emitWord(dWord(base, regOp.reg));
    }

    // `lpm` (R0 <- (Z)), `lpm rd, (r30)` and `lpm rd, ai (r30)`.
    void encodeLpm(const std::vector<Operand> &ops) {
        if (ops.empty()) {
            emitWord(0x95C8);
            return;
        }
        if (ops.size() != 2 || ops[0].kind != Operand::Reg) usage("lpm");
        const Operand &a = ops[1];
        if ((a.kind != Operand::RegDeferred && a.kind != Operand::AutoInc) || a.reg != 30) {
            fail("'lpm' reads program memory only through Z (r30): '(r30)' or 'ai (r30)'");
        }
        checkPointerOverlap("lpm", a, ops[0].reg);
        emitWord(dWord(a.kind == Operand::AutoInc ? 0x9005 : 0x9004, ops[0].reg));
    }

    void encodeIn(const std::vector<Operand> &ops) {
        if (ops.size() != 2) usage("in");
        int d = regOf(ops[0], "in", "rd, A");
        uint32_t a = static_cast<uint32_t>(immOf(ops[1], "in", "rd, A", 0, 63, "I/O address"));
        emitWord(static_cast<uint16_t>(0xB000 | (((a >> 4) & 0x3) << 9) | (((d >> 4) & 1) << 8) | ((d & 0xF) << 4) |
                                         (a & 0xF)));
    }
    void encodeOut(const std::vector<Operand> &ops) {
        if (ops.size() != 2) usage("out");
        uint32_t a = static_cast<uint32_t>(immOf(ops[0], "out", "A, rr", 0, 63, "I/O address"));
        int r = regOf(ops[1], "out", "A, rr");
        emitWord(static_cast<uint16_t>(0xB800 | (((a >> 4) & 0x3) << 9) | (((r >> 4) & 1) << 8) | ((r & 0xF) << 4) |
                                         (a & 0xF)));
    }

    // `sbi`/`cbi`/`sbic`/`sbis`: `1001 10oo AAAA Abbb`, A 0-31 (the low I/O registers).
    void encodeIoBit(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 2) usage(mnemonic, "A, b");
        uint32_t a = static_cast<uint32_t>(immOf(ops[0], mnemonic, "A, b", 0, 31, "I/O address"));
        uint32_t b = static_cast<uint32_t>(immOf(ops[1], mnemonic, "A, b", 0, 7, "bit number"));
        emitWord(static_cast<uint16_t>(base | (a << 3) | b));
    }

    // `bst`/`bld`/`sbrc`/`sbrs`: `1111 1ood dddd 0bbb`.
    void encodeRegBit(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 2) usage(mnemonic, "rd, b");
        int d = regOf(ops[0], mnemonic, "rd, b");
        uint32_t b = static_cast<uint32_t>(immOf(ops[1], mnemonic, "rd, b", 0, 7, "bit number"));
        emitWord(static_cast<uint16_t>(dWord(base, d) | b));
    }

    void encodeMovw(const std::vector<Operand> &ops) {
        if (ops.size() != 2) usage("movw", "rd, rr");
        int d = regOf(ops[0], "movw", "rd, rr"), r = regOf(ops[1], "movw", "rd, rr");
        if (d % 2 != 0 || r % 2 != 0) fail("'movw': registers must be even-numbered (the low half of a pair)");
        emitWord(static_cast<uint16_t>(0x0100 | ((d >> 1) << 4) | (r >> 1)));
    }

    // A PC-relative word displacement to `expr`, relative to the word after this one
    // (`PC <- PC + k + 1`); always same-file.
    int64_t relativeWords(const std::vector<Syllable> &expr, const std::string &mnemonic, int64_t lo, int64_t hi) {
        std::string externalName;
        uint32_t targetAddr = evalExpr(expr, &externalName);
        if (stage_ != 2) return 0;
        if (!externalName.empty()) fail("'" + mnemonic + "': target '" + externalName + "' isn't defined in this file");
        int64_t bytes = static_cast<int64_t>(targetAddr) - static_cast<int64_t>(orgBase_ + offset_ + 2);
        if (bytes % 2 != 0) fail("'" + mnemonic + "': target must be word-aligned (an even byte address)");
        int64_t k = bytes / 2;
        if (k < lo || k > hi) {
            fail("'" + mnemonic + "': target out of range (" + std::to_string(lo) + ".." + std::to_string(hi) +
                 " words)");
        }
        return k;
    }

    // `rjmp`/`rcall`: `110o kkkk kkkk kkkk`, a 12-bit signed word displacement.
    void encodeRelWord12(uint16_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (ops.size() != 1 || ops[0].kind != Operand::Label) usage(mnemonic, "k");
        int64_t k = relativeWords(ops[0].expr, mnemonic, -2048, 2047);
        emitWord(static_cast<uint16_t>(base | (static_cast<uint32_t>(k) & 0xFFF)));
    }

    // `brbs`/`brbc` and their aliases: `1111 0okk kkkk ksss` (o=0 branches if SREG bit s is set,
    // o=1 if it's clear), a 7-bit signed word displacement.
    void encodeBranch(bool branchIfClear, int s, const Operand &target, const std::string &mnemonic) {
        int64_t k = relativeWords(target.expr, mnemonic, -64, 63);
        emitWord(static_cast<uint16_t>(0xF000 | (branchIfClear ? 0x0400 : 0) | ((static_cast<uint32_t>(k) & 0x7F) << 3) |
                                         (s & 0x7)));
    }

    [[noreturn]] static void outOfProfile(const std::string &what, const std::string &why) {
        fail(what + " isn't available on the ATmega328P (avr5 core): " + why);
    }

    void noOperands(const std::vector<Operand> &ops, const std::string &mnemonic) {
        if (!ops.empty()) fail("'" + mnemonic + "' takes no operands");
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        static const std::unordered_map<std::string, uint16_t> rr = {
            {"add", 0x0C00}, {"adc", 0x1C00}, {"sub", 0x1800}, {"sbc", 0x0800}, {"and", 0x2000},
            {"or", 0x2800},  {"eor", 0x2400}, {"mov", 0x2C00}, {"cp", 0x1400},  {"cpc", 0x0400},
            {"cpse", 0x1000}, {"mul", 0x9C00},
        };
        if (auto it = rr.find(mnemonic); it != rr.end()) {
            encodeRR(it->second, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint16_t> rrSame = {
            {"lsl", 0x0C00}, {"rol", 0x1C00}, {"tst", 0x2000}, {"clr", 0x2400},
        };
        if (auto it = rrSame.find(mnemonic); it != rrSame.end()) {
            encodeRRSame(it->second, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint16_t> d1 = {
            {"com", 0x9400}, {"neg", 0x9401}, {"swap", 0x9402}, {"inc", 0x9403}, {"asr", 0x9405},
            {"lsr", 0x9406}, {"ror", 0x9407}, {"dec", 0x940A},  {"push", 0x920F}, {"pop", 0x900F},
        };
        if (auto it = d1.find(mnemonic); it != d1.end()) {
            encodeD(it->second, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint16_t> kd = {
            {"ldi", 0xE000}, {"cpi", 0x3000}, {"subi", 0x5000}, {"sbci", 0x4000},
            {"andi", 0x7000}, {"ori", 0x6000}, {"sbr", 0x6000},
        };
        if (auto it = kd.find(mnemonic); it != kd.end()) {
            encodeKD(it->second, ops, mnemonic);
            return;
        }
        if (mnemonic == "cbr") { encodeKD(0x7000, ops, mnemonic, /*complement=*/true); return; }
        if (mnemonic == "ser") {
            if (ops.size() != 1) usage(mnemonic, "rd");
            int d = regOf(ops[0], mnemonic, "rd");
            if (d < 16) fail("'ser': register must be r16-r31, not 'r" + std::to_string(d) + "'");
            emitWord(static_cast<uint16_t>(0xEF0F | ((d - 16) << 4)));
            return;
        }
        if (mnemonic == "muls") { encodeSignedMul(0x0200, 31, ops, mnemonic); return; }
        static const std::unordered_map<std::string, uint16_t> mul23 = {
            {"mulsu", 0x0300}, {"fmul", 0x0308}, {"fmuls", 0x0380}, {"fmulsu", 0x0388},
        };
        if (auto it = mul23.find(mnemonic); it != mul23.end()) {
            encodeSignedMul(it->second, 23, ops, mnemonic);
            return;
        }
        if (mnemonic == "adiw") { encodeAdiw(0x9600, ops, mnemonic); return; }
        if (mnemonic == "sbiw") { encodeAdiw(0x9700, ops, mnemonic); return; }
        if (mnemonic == "movw") { encodeMovw(ops); return; }
        if (mnemonic == "in") { encodeIn(ops); return; }
        if (mnemonic == "out") { encodeOut(ops); return; }
        static const std::unordered_map<std::string, uint16_t> ioBit = {
            {"cbi", 0x9800}, {"sbic", 0x9900}, {"sbi", 0x9A00}, {"sbis", 0x9B00},
        };
        if (auto it = ioBit.find(mnemonic); it != ioBit.end()) {
            encodeIoBit(it->second, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint16_t> regBit = {
            {"bld", 0xF800}, {"bst", 0xFA00}, {"sbrc", 0xFC00}, {"sbrs", 0xFE00},
        };
        if (auto it = regBit.find(mnemonic); it != regBit.end()) {
            encodeRegBit(it->second, ops, mnemonic);
            return;
        }
        if (mnemonic == "bset" || mnemonic == "bclr") {
            if (ops.size() != 1) usage(mnemonic);
            uint32_t s = static_cast<uint32_t>(immOf(ops[0], mnemonic, "s", 0, 7, "SREG bit"));
            emitWord(static_cast<uint16_t>((mnemonic == "bset" ? 0x9408 : 0x9488) | (s << 4)));
            return;
        }
        // SREG flag aliases of bset/bclr, by bit: C Z N V S H T I.
        static const std::unordered_map<std::string, std::pair<bool, int>> flags = {
            {"sec", {true, 0}}, {"clc", {false, 0}}, {"sez", {true, 1}}, {"clz", {false, 1}},
            {"sen", {true, 2}}, {"cln", {false, 2}}, {"sev", {true, 3}}, {"clv", {false, 3}},
            {"ses", {true, 4}}, {"cls", {false, 4}}, {"seh", {true, 5}}, {"clh", {false, 5}},
            {"set", {true, 6}}, {"clt", {false, 6}}, {"sei", {true, 7}}, {"cli", {false, 7}},
        };
        if (auto it = flags.find(mnemonic); it != flags.end()) {
            noOperands(ops, mnemonic);
            emitWord(static_cast<uint16_t>((it->second.first ? 0x9408 : 0x9488) | (it->second.second << 4)));
            return;
        }
        if (mnemonic == "ld") { encodeLoadStore(ops, mnemonic, false, false); return; }
        if (mnemonic == "ldd") { encodeLoadStore(ops, mnemonic, false, true); return; }
        if (mnemonic == "st") { encodeLoadStore(ops, mnemonic, true, false); return; }
        if (mnemonic == "std") { encodeLoadStore(ops, mnemonic, true, true); return; }
        if (mnemonic == "lds") {
            if (ops.size() != 2 || ops[0].kind != Operand::Reg || ops[1].kind != Operand::Label) usage(mnemonic);
            emitWord(dWord(0x9000, ops[0].reg));
            emitDataAddress(ops[1].expr, mnemonic);
            return;
        }
        if (mnemonic == "sts") {
            if (ops.size() != 2 || ops[0].kind != Operand::Label || ops[1].kind != Operand::Reg) usage(mnemonic);
            emitWord(dWord(0x9200, ops[1].reg));
            emitDataAddress(ops[0].expr, mnemonic);
            return;
        }
        if (mnemonic == "lpm") { encodeLpm(ops); return; }
        if (mnemonic == "spm") {
            if (ops.size() == 1 && ops[0].kind == Operand::AutoInc && ops[0].reg == 30) {
                outOfProfile("'spm ai (r30)'", "post-incrementing SPM is XMEGA-only");
            }
            noOperands(ops, mnemonic);
            emitWord(0x95E8);
            return;
        }
        if (mnemonic == "call") { encodeLongJump(0x940E, ops, mnemonic); return; }
        if (mnemonic == "jmp") { encodeLongJump(0x940C, ops, mnemonic); return; }
        if (mnemonic == "rjmp") { encodeRelWord12(0xC000, ops, mnemonic); return; }
        if (mnemonic == "rcall") { encodeRelWord12(0xD000, ops, mnemonic); return; }
        if (mnemonic == "brbs" || mnemonic == "brbc") {
            if (ops.size() != 2 || ops[1].kind != Operand::Label) usage(mnemonic);
            int s = static_cast<int>(immOf(ops[0], mnemonic, "s, k", 0, 7, "SREG bit"));
            encodeBranch(mnemonic == "brbc", s, ops[1], mnemonic);
            return;
        }
        // Conditional-branch aliases of brbs/brbc: (branch if clear, SREG bit).
        static const std::unordered_map<std::string, std::pair<bool, int>> branches = {
            {"brcs", {false, 0}}, {"brlo", {false, 0}}, {"brcc", {true, 0}}, {"brsh", {true, 0}},
            {"breq", {false, 1}}, {"brne", {true, 1}},  {"brmi", {false, 2}}, {"brpl", {true, 2}},
            {"brvs", {false, 3}}, {"brvc", {true, 3}},  {"brlt", {false, 4}}, {"brge", {true, 4}},
            {"brhs", {false, 5}}, {"brhc", {true, 5}},  {"brts", {false, 6}}, {"brtc", {true, 6}},
            {"brie", {false, 7}}, {"brid", {true, 7}},
        };
        if (auto it = branches.find(mnemonic); it != branches.end()) {
            if (ops.size() != 1 || ops[0].kind != Operand::Label) usage(mnemonic, "k");
            encodeBranch(it->second.first, it->second.second, ops[0], mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint16_t> implied = {
            {"nop", 0x0000}, {"ret", 0x9508}, {"reti", 0x9518}, {"icall", 0x9509}, {"ijmp", 0x9409},
            {"sleep", 0x9588}, {"break", 0x9598}, {"wdr", 0x95A8},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            noOperands(ops, mnemonic);
            emitWord(it->second);
            return;
        }
        if (mnemonic == "ldiw") { encodeLdiw(ops, /*codeSpace=*/false, mnemonic); return; }
        if (mnemonic == "ldiwc") { encodeLdiw(ops, /*codeSpace=*/true, mnemonic); return; }
        if (mnemonic == "elpm") outOfProfile("'elpm'", "it needs RAMPZ, which only parts with more than 64 KB flash have");
        if (mnemonic == "eijmp" || mnemonic == "eicall") {
            outOfProfile("'" + mnemonic + "'", "it needs EIND, which only parts with more than 128 KB flash have");
        }
        if (mnemonic == "xch" || mnemonic == "las" || mnemonic == "lac" || mnemonic == "lat") {
            outOfProfile("'" + mnemonic + "'", "the read-modify-write SRAM instructions are XMEGA-only");
        }
        if (mnemonic == "des") outOfProfile("'des'", "the DES round instruction is XMEGA-only");
        fail("unknown instruction '" + mnemonic + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;

    std::unordered_map<std::string, uint32_t> dataLabels_;
    uint32_t dataCursorStart_;
    uint32_t dataCursor_ = 0;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kAVRCoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());
    obj.dataSize = a.dataSize();

    for (const auto &kv : a.labels()) {
        obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
    }
    for (const auto &kv : a.dataLabels()) {
        obj.symbols.push_back({kv.first, kv.second - a.dataBase(), /*isDefined=*/true, /*isData=*/true});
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
        obj.relocations.push_back({r.offset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.cpp's own
// writeDebugMap(), which this mirrors - minus any RELATIVE-flag/base-shift
// handling, since labels() already holds plain final addresses for a
// whole-program org <realBase> compile). `symbols` is the exact
// (label, isFunc) list the codegen's own debugSymbols_ collects, not a
// prefix guess over every label this assembler ever sees.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                           const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        // A Global's own "ram N" reservation binds into dataLabels_, not the
        // ordinary code-address labels_ every FUNC symbol (and every other
        // target's own Global) resolves through - see this file's own "ram"
        // interception in buildLine().
        auto it = a.labels().find(name);
        uint32_t addr = (it != a.labels().end()) ? it->second : a.dataLabels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_" - see label()
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleAVR(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleAVRDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleAVRObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
