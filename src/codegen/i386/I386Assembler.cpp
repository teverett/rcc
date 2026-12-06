#include "I386Assembler.h"

#include <algorithm>
#include <sstream>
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

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("I386Assembler: " + msg); }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ---
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// Reg carries a register index and whether it's `al` (is8), the only 8-bit register this
// dialect uses. Mem is one of three shapes: [label], [ebx] (memHasEbx), or [label+ebx]
// (both, expr holding the label). Imm is a literal number or a bare symbol branch target.
struct Operand {
    enum Kind { Reg, Mem, Imm } kind = Imm;
    int reg = -1;
    bool is8 = false;   // al
    bool is16 = false;  // ax
    // "byte [...]"/"word [...]" size override for a narrower-than-int load/store; None
    // means the plain 32-bit form. "dword [...]"/"qword [...]" instead pick which x87
    // memory-operand opcode form (m32real/m32int vs m64real) an "f"-mnemonic uses - the x87
    // instructions are the only ones that ever look at Dword/Qword (an ordinary "mov"'s own
    // 32-bit form never needs a size word at all, since that's just its unmarked default).
    enum MemSize { None, Byte, Word, Dword, Qword } memSize = None;
    bool memHasEbx = false;
    bool memHasEbp = false;
    bool memHasDisp = false;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, Db, Dw, Dd, Instr, DebugLine } kind = None;
    int debugLine = 0;  // DebugLine
    std::vector<std::vector<Syllable>> exprList;  // Org (1) / Db,Dw,Dd (N)
    std::string mnemonic;                          // Instr
    std::vector<Operand> operands;                 // Instr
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

// `cl` shares ecx's index; `al` is handled separately in buildOperand() since it needs its
// own 8-bit immediate/instruction forms, not just a shared index.
int regIndex(const std::string &nameLower) {
    static const std::unordered_map<std::string, int> regs = {
        {"eax", 0}, {"ecx", 1}, {"edx", 2}, {"ebx", 3}, {"esp", 4}, {"ebp", 5}, {"esi", 6}, {"edi", 7}, {"cl", 1},
    };
    auto it = regs.find(nameLower);
    return it != regs.end() ? it->second : -1;
}

// Classifies `[...]` and plain-expr operand text into the shapes in Operand's comment.
Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    Operand op;
    if (ctx->LBRACKET()) {
        op.kind = Operand::Mem;
        if (ctx->size) {
            std::string sizeLower = toLower(ctx->size->getText());
            if (sizeLower == "byte") {
                op.memSize = Operand::Byte;
            } else if (sizeLower == "word") {
                op.memSize = Operand::Word;
            } else if (sizeLower == "dword") {
                op.memSize = Operand::Dword;
            } else if (sizeLower == "qword") {
                op.memSize = Operand::Qword;
            } else {
                fail("unrecognized memory operand size '" + ctx->size->getText() + "'");
            }
        }
        auto syls = exprToSyllables(ctx->expr());
        auto isEbx = [](const Syllable &s) { return s.kind == SylKind::Symbol && toLower(s.text) == "ebx"; };
        auto isEbp = [](const Syllable &s) { return s.kind == SylKind::Symbol && toLower(s.text) == "ebp"; };
        if (syls.size() == 1 && isEbx(syls[0])) {
            op.memHasEbx = true;
            op.memHasDisp = false;
        } else if (syls.size() == 2 && isEbx(syls[0]) && !isEbx(syls[1])) {
            op.memHasEbx = true;
            op.memHasDisp = true;
            op.expr = {syls[1]};
        } else if (syls.size() == 2 && isEbx(syls[1]) && !isEbx(syls[0])) {
            op.memHasEbx = true;
            op.memHasDisp = true;
            op.expr = {syls[0]};
        } else if (syls.size() == 2 && isEbp(syls[0]) && !isEbp(syls[1])) {
            op.memHasEbp = true;
            op.memHasDisp = true;
            op.expr = {syls[1]};
        } else if (std::none_of(syls.begin(), syls.end(),
                                [&](const Syllable &sy) { return isEbx(sy) || isEbp(sy); })) {
            // No register at all: an absolute address, e.g. `[label]` or `[label+4]`.
            op.memHasEbx = false;
            op.memHasDisp = true;
            op.expr = syls;
        } else {
            fail("unrecognized memory operand shape");
        }
        return op;
    }
    auto syls = exprToSyllables(ctx->expr());
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        std::string lower = toLower(syls[0].text);
        if (lower == "al") {
            op.kind = Operand::Reg;
            op.reg = 0;
            op.is8 = true;
            return op;
        }
        if (lower == "ax") {
            op.kind = Operand::Reg;
            op.reg = 0;
            op.is16 = true;
            return op;
        }
        // `dx` shares edx's index, same convention as `cl`/ecx above - only ever used as the
        // variable-port operand of `in`/`out` in this dialect, never as a general 16-bit GPR.
        if (lower == "dx") {
            op.kind = Operand::Reg;
            op.reg = 2;
            op.is16 = true;
            return op;
        }
        if (int r = regIndex(lower); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
    }
    op.kind = Operand::Imm;
    op.expr = std::move(syls);
    return op;
}

class ThrowingErrorListener : public antlr4::BaseErrorListener {
   public:
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t line, size_t col, const std::string &msg,
                      std::exception_ptr) override {
        fail(std::to_string(line) + ":" + std::to_string(col) + ": " + msg);
    }
};

Line buildLine(RccAsmParser::LineContext *ctx) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) fail("'='-style equates aren't part of this dialect");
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
    if (mnemonic == "db" || mnemonic == "dw" || mnemonic == "dd") {
        line.kind = mnemonic == "db" ? Line::Db : mnemonic == "dw" ? Line::Dw : Line::Dd;
        for (auto *op : instr->operand()) {
            if (op->LBRACKET()) fail("'" + mnemonic + "' operand can't be bracketed");
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op - not a real instruction, so
    // it's intercepted here the same way "org" is. Emits no byte and doesn't
    // advance `offset_`; Assembler::processLine() just records (current
    // address, N) into debugLines_ when it sees one.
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
    antlr4::ANTLRInputStream input(text);
    RccAsmLexer lexer(&input);
    ThrowingErrorListener errors;
    lexer.removeErrorListeners();
    lexer.addErrorListener(&errors);

    antlr4::CommonTokenStream tokens(&lexer);
    RccAsmParser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&errors);

    RccAsmParser::ProgramContext *prog = parser.program();

    std::vector<Line> lines;
    for (auto *lineCtx : prog->line()) lines.push_back(buildLine(lineCtx));
    return lines;
}

// symbolName is the unresolved reference, or the reserved pseudo-symbol ".." for a
// same-file address that needs a base-shift once linked.
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

// --- Two-pass assembly ---
// `org` is called exactly once, at the top: one flat image, no section switching.
class Assembler {
   public:
    explicit Assembler(bool allowExternal, bool allowI486 = false, bool allowI586 = false)
        : allowExternal_(allowExternal), allowI486_(allowI486 || allowI586), allowI586_(allowI586) {}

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

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        orgBase_ = 0;
        for (const auto &line : lines) processLine(line);
    }

    uint32_t currentAddr() const { return orgBase_ + static_cast<uint32_t>(bytes_.size()); }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = currentAddr();
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(evalExpr(e)));
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(evalExpr(e)));
                return;
            case Line::Dd:
                // Routed through emitAbs32() so a symbol gets the same relocation treatment
                // as a label used as a 32-bit immediate.
                for (const auto &e : line.exprList) emitAbs32(e);
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                // No byte emitted, `bytes_` untouched - this marker just
                // attributes whatever address the NEXT real instruction
                // lands at to a source line, same as a label would.
                if (stage_ == 2) debugLines_.push_back({currentAddr(), line.debugLine});
                return;
        }
    }

    // Any local address reference, not just an external one, needs a relocation here once
    // allowExternal_ is set.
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

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal = nullptr, bool *wasLocalAddress = nullptr) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
                return static_cast<uint32_t>(std::stoul(t.substr(2), nullptr, 16));
            }
            return static_cast<uint32_t>(std::stoul(t));
        }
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

    // --- byte/word/dword emission --------------------------------
    void emit8(uint8_t b) { bytes_.push_back(b); }
    void emit16(uint16_t w) {
        emit8(static_cast<uint8_t>(w & 0xFF));
        emit8(static_cast<uint8_t>((w >> 8) & 0xFF));
    }
    void emit32(uint32_t v) {
        emit16(static_cast<uint16_t>(v & 0xFFFF));
        emit16(static_cast<uint16_t>((v >> 16) & 0xFFFF));
    }

    static uint8_t requireReg(const Operand &op, const std::string &mnemonic) {
        if (op.kind != Operand::Reg) fail("'" + mnemonic + "' needs a register operand");
        return static_cast<uint8_t>(op.reg);
    }
    static const Operand &requireOperand(const std::vector<Operand> &ops, size_t i, const std::string &mnemonic) {
        if (ops.size() <= i) fail("'" + mnemonic + "': missing operand");
        return ops[i];
    }

    // Encodes one of the three memory-operand shapes as an i386 ModRM [+disp32] pair; `reg`
    // carries the instruction's other register field.
    void emitModRMMem(const Operand &mem, uint8_t reg) {
        if (mem.memHasEbx && !mem.memHasDisp) {
            emit8(static_cast<uint8_t>(0x00 | (reg << 3) | 0x03));  // mod=00, rm=011 (ebx)
            return;
        }
        if (mem.memHasEbx && mem.memHasDisp) {
            emit8(static_cast<uint8_t>(0x80 | (reg << 3) | 0x03));  // mod=10, rm=011 (ebx), disp32 follows
            emitAbs32(mem.expr);
            return;
        }
        if (mem.memHasEbp) {
            // mod=10, rm=101 (ebp); mod=01 (8-bit disp) is never used since addr()
            // (I386Codegen.h) never emits a zero displacement.
            emit8(static_cast<uint8_t>(0x80 | (reg << 3) | 0x05));
            emitAbs32(mem.expr);
            return;
        }
        // direct [label]: mod=00, rm=101, disp32-only addressing
        emit8(static_cast<uint8_t>(0x00 | (reg << 3) | 0x05));
        emitAbs32(mem.expr);
    }

    // Every absolute 32-bit address reference passes through here. Records a relocation
    // against the ".." pseudo-symbol when the reference needs this object's own base added,
    // plus one against the real symbol name if it's not yet defined in this object.
    void emitAbs32(const std::vector<Syllable> &expr) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(expr, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset(), "..", kI386RelocAbs32});
            if (!externalName.empty()) relocations_.push_back({offset(), externalName, kI386RelocAbs32});
        }
        emit32(v);
    }

    uint32_t offset() const { return static_cast<uint32_t>(bytes_.size()); }

    // Exactly the mnemonic/operand-shape combinations I386Codegen.cpp emits, not a general
    // i386 encoder.
    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        if (mnemonic == "ret" || mnemonic == "hlt" || mnemonic == "cli" || mnemonic == "sti" || mnemonic == "cdq") {
            static const std::unordered_map<std::string, uint8_t> simple = {
                {"ret", 0xC3}, {"hlt", 0xF4}, {"cli", 0xFA}, {"sti", 0xFB}, {"cdq", 0x99},
            };
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emit8(simple.at(mnemonic));
            return;
        }
        if (mnemonic == "push" || mnemonic == "pop") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emit8(static_cast<uint8_t>((mnemonic == "push" ? 0x50 : 0x58) | r));
            return;
        }
        if (mnemonic == "not" || mnemonic == "neg" || mnemonic == "mul" || mnemonic == "imul" ||
            mnemonic == "div" || mnemonic == "idiv") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            static const std::unordered_map<std::string, uint8_t> ext = {
                {"not", 2}, {"neg", 3}, {"mul", 4}, {"imul", 5}, {"div", 6}, {"idiv", 7},
            };
            emit8(0xF7);
            emit8(static_cast<uint8_t>(0xC0 | (ext.at(mnemonic) << 3) | r));
            return;
        }
        if (mnemonic == "shl" || mnemonic == "shr" || mnemonic == "sar") {
            // Two shapes: variable-count register form (<reg>,cl) and immediate-count form
            // (<reg>,<N>).
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            const Operand &count = requireOperand(ops, 1, mnemonic);
            uint8_t ext = mnemonic == "shl" ? 4 : mnemonic == "shr" ? 5 : 7;
            if (count.kind == Operand::Reg && count.reg == 1) {
                emit8(0xD3);
                emit8(static_cast<uint8_t>(0xC0 | (ext << 3) | r));
                return;
            }
            if (count.kind == Operand::Imm) {
                emit8(0xC1);
                emit8(static_cast<uint8_t>(0xC0 | (ext << 3) | r));
                emit8(static_cast<uint8_t>(evalExpr(count.expr) & 0xFF));
                return;
            }
            fail("'" + mnemonic + "': count operand must be cl or a literal");
        }
        if (mnemonic == "mov") {
            const Operand &dst = requireOperand(ops, 0, mnemonic);
            const Operand &src = requireOperand(ops, 1, mnemonic);
            if (dst.kind == Operand::Reg && dst.is8 && src.kind == Operand::Imm) {
                emit8(static_cast<uint8_t>(0xB0 | dst.reg));
                emit8(static_cast<uint8_t>(evalExpr(src.expr) & 0xFF));
                return;
            }
            if (dst.kind == Operand::Reg && src.kind == Operand::Imm) {
                emit8(static_cast<uint8_t>(0xB8 | dst.reg));
                emitAbs32(src.expr);
                return;
            }
            if (dst.kind == Operand::Reg && src.kind == Operand::Reg) {
                emit8(0x89);
                emit8(static_cast<uint8_t>(0xC0 | (src.reg << 3) | dst.reg));
                return;
            }
            if (dst.kind == Operand::Reg && src.kind == Operand::Mem && src.memSize == Operand::None) {
                // [label] with no base register uses the moffs8/16/32 shortcut, valid only for
                // al/ax/eax - every other destination register goes through the general ModRM
                // form below. Both forms must still size themselves off dst.is8/is16: a bare
                // register-0 check alone (the only thing this used to test) matches al and ax
                // too, not just eax, and silently reading/writing a full 32 bits for either of
                // those overruns whatever narrower memory the label actually names (confirmed
                // against a real miscompile: kunix's own `mov al, [some_uint8_t_global]` came
                // out as a bare A1, pulling in 3 bytes of neighboring memory into eax instead of
                // just that one byte into al).
                if (dst.reg == 0 && !src.memHasEbx && !src.memHasEbp) {
                    if (dst.is8) {
                        emit8(0xA0);
                        emitAbs32(src.expr);
                        return;
                    }
                    if (dst.is16) {
                        emit8(0x66);
                        emit8(0xA1);
                        emitAbs32(src.expr);
                        return;
                    }
                    emit8(0xA1);
                    emitAbs32(src.expr);
                    return;
                }
                if (dst.is8) {
                    emit8(0x8A);
                    emitModRMMem(src, dst.reg);
                    return;
                }
                if (dst.is16) {
                    emit8(0x66);
                    emit8(0x8B);
                    emitModRMMem(src, dst.reg);
                    return;
                }
                emit8(0x8B);
                emitModRMMem(src, dst.reg);
                return;
            }
            if (dst.kind == Operand::Mem && dst.memSize == Operand::None && src.kind == Operand::Reg) {
                // Same moffs8/16/32-shortcut-vs-ModRM split, and the same is8/is16 sizing this
                // function's matching read-side branch above needs - see its own comment.
                if (src.reg == 0 && !dst.memHasEbx && !dst.memHasEbp) {
                    if (src.is8) {
                        emit8(0xA2);
                        emitAbs32(dst.expr);
                        return;
                    }
                    if (src.is16) {
                        emit8(0x66);
                        emit8(0xA3);
                        emitAbs32(dst.expr);
                        return;
                    }
                    emit8(0xA3);
                    emitAbs32(dst.expr);
                    return;
                }
                if (src.is8) {
                    emit8(0x88);
                    emitModRMMem(dst, static_cast<uint8_t>(src.reg));
                    return;
                }
                if (src.is16) {
                    emit8(0x66);
                    emit8(0x89);
                    emitModRMMem(dst, static_cast<uint8_t>(src.reg));
                    return;
                }
                emit8(0x89);
                emitModRMMem(dst, src.reg);
                return;
            }
            // r/m8,r8 form (88 /r): writes only the one byte.
            if (dst.kind == Operand::Mem && dst.memSize == Operand::Byte && src.kind == Operand::Reg && src.is8) {
                emit8(0x88);
                emitModRMMem(dst, static_cast<uint8_t>(src.reg));
                return;
            }
            // r/m16,r16 form: the 32-bit 89 /r form with a 0x66 operand-size override prefix.
            if (dst.kind == Operand::Mem && dst.memSize == Operand::Word && src.kind == Operand::Reg && src.is16) {
                emit8(0x66);
                emit8(0x89);
                emitModRMMem(dst, static_cast<uint8_t>(src.reg));
                return;
            }
            fail("'mov': unsupported operand combination in this dialect");
        }
        if (mnemonic == "movzx" || mnemonic == "movsx") {
            // 0F B6/B7 zero-extend, 0F BE/BF sign-extend; byte vs word selects B6/BE vs
            // B7/BF.
            const Operand &dst = requireOperand(ops, 0, mnemonic);
            const Operand &src = requireOperand(ops, 1, mnemonic);
            if (dst.kind != Operand::Reg || dst.is8 || dst.is16) {
                fail("'" + mnemonic + "': destination must be a full 32-bit register");
            }
            bool zx = mnemonic == "movzx";
            if (src.kind == Operand::Reg && (src.is8 || src.is16)) {
                emit8(0x0F);
                emit8(src.is8 ? (zx ? 0xB6 : 0xBE) : (zx ? 0xB7 : 0xBF));
                emit8(static_cast<uint8_t>(0xC0 | (dst.reg << 3) | src.reg));
                return;
            }
            if (src.kind != Operand::Mem || src.memSize == Operand::None) {
                fail("'" + mnemonic + "': source must be al/ax or a sized memory operand (byte/word [...])");
            }
            emit8(0x0F);
            emit8(src.memSize == Operand::Byte ? (zx ? 0xB6 : 0xBE) : (zx ? 0xB7 : 0xBF));
            emitModRMMem(src, static_cast<uint8_t>(dst.reg));
            return;
        }
        if (mnemonic == "lea") {
            // 8D /r: computes an effective address without touching memory.
            if (ops.size() != 2 || ops[0].kind != Operand::Reg || ops[1].kind != Operand::Mem) {
                fail("'lea' needs a register destination and a memory source in this dialect");
            }
            emit8(0x8D);
            emitModRMMem(ops[1], static_cast<uint8_t>(ops[0].reg));
            return;
        }
        if (mnemonic == "add" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg &&
            requireOperand(ops, 0, mnemonic).reg != 0 && requireOperand(ops, 1, mnemonic).kind == Operand::Imm) {
            // 81 /0 id (full imm32 add), for any register but eax (which has its own
            // shorter 05-opcode form below).
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emit8(0x81);
            emit8(static_cast<uint8_t>(0xC0 | (0 << 3) | dst));
            emitAbs32(requireOperand(ops, 1, mnemonic).expr);
            return;
        }
        if (mnemonic == "sub" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg &&
            requireOperand(ops, 1, mnemonic).kind == Operand::Imm) {
            // 83 /5 ib (sign-extended imm8 sub) when the immediate fits a signed byte, else
            // 81 /5 id (full imm32 sub) - a function's own frame size (this form's main use,
            // via 'sub esp, <frameSize>' in the prologue) routinely exceeds 127 bytes.
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint32_t imm = evalExpr(requireOperand(ops, 1, mnemonic).expr);
            if (imm > 0x7F && imm < 0xFFFFFF80) {
                emit8(0x81);
                emit8(static_cast<uint8_t>(0xC0 | (5 << 3) | dst));
                emit32(imm);
            } else {
                emit8(0x83);
                emit8(static_cast<uint8_t>(0xC0 | (5 << 3) | dst));
                emit8(static_cast<uint8_t>(imm & 0xFF));
            }
            return;
        }
        if (mnemonic == "in") {
            // E4 ib: al, imm8 port. EC/0x66 ED: al/ax, dx port - the only two port-register
            // forms this dialect needs (an ATA/IDE PIO disk driver's own ports are all
            // literal <256 for control registers, but the 16-bit data register is read in a
            // tight loop where the port is more naturally kept in dx).
            const Operand &dst = requireOperand(ops, 0, mnemonic);
            const Operand &port = requireOperand(ops, 1, mnemonic);
            if (dst.kind != Operand::Reg || dst.reg != 0 || !(dst.is8 || dst.is16)) {
                fail("'in': destination must be al or ax");
            }
            if (port.kind == Operand::Imm) {
                if (dst.is16) fail("'in': ax source only supports a dx port, not a literal");
                // E4 ib only has one immediate byte to hold the port in - silently truncating
                // an out-of-range literal (e.g. a real ATA/IDE register at 0x1F0-0x1F7, which
                // doesn't fit in 8 bits at all) would assemble a wrong-port read with no
                // diagnostic; confirmed this session, booting a real two-stage i386-pcbios
                // kernel under qemu-system-i386, that this is exactly the mistake a disk
                // driver's own author is likely to make by hand - `in al, dx` (with the real
                // port loaded into dx first) is this dialect's only way to reach such a port.
                uint32_t portVal = evalExpr(port.expr);
                if (portVal > 0xFF) fail("'in': literal port " + std::to_string(portVal) +
                                          " doesn't fit in 8 bits - load it into dx and use 'in al, dx' instead");
                emit8(0xE4);
                emit8(static_cast<uint8_t>(portVal));
                return;
            }
            if (port.kind == Operand::Reg && port.is16 && port.reg == 2) {
                if (dst.is16) emit8(0x66);
                emit8(dst.is16 ? 0xED : 0xEC);
                return;
            }
            fail("'in': port must be a literal (al only) or dx");
        }
        if (mnemonic == "out") {
            // E6 ib: imm8 port, al source. EE/0x66 EF: dx port, al/ax source - see 'in' above.
            const Operand &port = requireOperand(ops, 0, mnemonic);
            const Operand &src = requireOperand(ops, 1, mnemonic);
            if (src.kind != Operand::Reg || src.reg != 0 || !(src.is8 || src.is16)) {
                fail("'out': source must be al or ax");
            }
            if (port.kind == Operand::Imm) {
                if (src.is16) fail("'out': ax source only supports a dx port, not a literal");
                // Same out-of-range-literal-port check as 'in' above, for the same reason.
                uint32_t portVal = evalExpr(port.expr);
                if (portVal > 0xFF) fail("'out': literal port " + std::to_string(portVal) +
                                          " doesn't fit in 8 bits - load it into dx and use 'out dx, al' instead");
                emit8(0xE6);
                emit8(static_cast<uint8_t>(portVal));
                return;
            }
            if (port.kind == Operand::Reg && port.is16 && port.reg == 2) {
                if (src.is16) emit8(0x66);
                emit8(src.is16 ? 0xEF : 0xEE);
                return;
            }
            fail("'out': port must be a literal or dx");
        }
        if (mnemonic == "add" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg &&
            requireOperand(ops, 0, mnemonic).reg == 0 && requireOperand(ops, 1, mnemonic).kind == Operand::Imm) {
            // 05: eax-specific short immediate add form.
            emit8(0x05);
            emitAbs32(requireOperand(ops, 1, mnemonic).expr);
            return;
        }
        if (mnemonic == "and" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg &&
            requireOperand(ops, 1, mnemonic).kind == Operand::Imm) {
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emit8(0x81);
            emit8(static_cast<uint8_t>(0xC0 | (4 << 3) | dst));
            emitAbs32(requireOperand(ops, 1, mnemonic).expr);
            return;
        }
        if (mnemonic == "add" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg &&
            requireOperand(ops, 1, mnemonic).kind == Operand::Mem) {
            // 03 /r: register+memory add form.
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emit8(0x03);
            emitModRMMem(requireOperand(ops, 1, mnemonic), dst);
            return;
        }
        if (mnemonic == "cmp" && requireOperand(ops, 1, mnemonic).kind == Operand::Imm) {
            // 83 /7 ib (sign-extended imm8 cmp).
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint32_t imm = evalExpr(requireOperand(ops, 1, mnemonic).expr);
            if (imm > 0x7F && imm < 0xFFFFFF80) fail("'cmp': immediate operand must fit in a signed byte");
            emit8(0x83);
            emit8(static_cast<uint8_t>(0xC0 | (7 << 3) | dst));
            emit8(static_cast<uint8_t>(imm & 0xFF));
            return;
        }
        static const std::unordered_map<std::string, uint8_t> aluRegReg = {
            {"add", 0x01}, {"sub", 0x29}, {"cmp", 0x39}, {"and", 0x21}, {"or", 0x09}, {"xor", 0x31},
            {"adc", 0x11}, {"sbb", 0x19},  // add/sub-with-carry, used for long-long add/sub
        };
        if (auto it = aluRegReg.find(mnemonic); it != aluRegReg.end()) {
            uint8_t dst = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t src = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            emit8(it->second);
            emit8(static_cast<uint8_t>(0xC0 | (src << 3) | dst));
            return;
        }
        if (mnemonic == "call" && requireOperand(ops, 0, mnemonic).kind == Operand::Reg) {
            // FF /2: near-indirect call through a register.
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emit8(0xFF);
            emit8(static_cast<uint8_t>(0xC0 | (2 << 3) | r));
            return;
        }
        if (mnemonic == "call" || mnemonic == "jmp") {
            // E8/E9 rel32. A same-object target's displacement is base-shift-invariant, so
            // a relocation is only needed when the target isn't defined in this object.
            const Operand &target = requireOperand(ops, 0, mnemonic);
            if (target.kind != Operand::Imm) fail("'" + mnemonic + "': target must be a label");
            std::string externalName;
            uint32_t targetAddr = evalExpr(target.expr, &externalName);
            emit8(mnemonic == "call" ? 0xE8 : 0xE9);
            if (stage_ == 2 && allowExternal_ && !externalName.empty()) {
                relocations_.push_back({offset(), externalName, kI386RelocRel32});
                emit32(0);
                return;
            }
            emit32(targetAddr - (currentAddr() + 4));
            return;
        }
        static const std::unordered_map<std::string, uint8_t> jcc = {
            {"je", 0x84}, {"jne", 0x85}, {"jl", 0x8C}, {"jle", 0x8E}, {"jg", 0x8F}, {"jge", 0x8D},
            {"jb", 0x82}, {"jae", 0x83}, {"jbe", 0x86}, {"ja", 0x87},  // unsigned counterparts
        };
        if (auto it = jcc.find(mnemonic); it != jcc.end()) {
            const Operand &target = requireOperand(ops, 0, mnemonic);
            if (target.kind != Operand::Imm) fail("'" + mnemonic + "': target must be a label");
            uint32_t targetAddr = evalExpr(target.expr);
            emit8(0x0F);
            emit8(it->second);
            emit32(targetAddr - (currentAddr() + 4));
            return;
        }
        // x87: fixed 2-byte sequences with no ModRM at all - see I386Codegen.cpp's own
        // comment on why no register-to-register x87 form (fadd st0,st1, ...) is needed
        // here: every float op spills through memory instead, mirroring the existing
        // eax/ebx integer convention.
        static const std::unordered_map<std::string, std::pair<uint8_t, uint8_t>> x87Simple = {
            {"fninit", {0xDB, 0xE3}}, {"fchs", {0xD9, 0xE0}},   {"fldz", {0xD9, 0xEE}},
            {"fcompp", {0xDE, 0xD9}}, {"fnstsw", {0xDF, 0xE0}},
            // "fstp st(0)" (real mnemonic "fdiscard" isn't; named this way here purely to
            // keep "fstp" itself unambiguously a memory-operand mnemonic in this dialect,
            // per the no-register-form x87 convention above) - pops ST0 without storing it
            // anywhere, used to discard a float/double expression statement's unused value.
            {"fdiscard", {0xDD, 0xD8}},
        };
        if (auto it = x87Simple.find(mnemonic); it != x87Simple.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emit8(it->second.first);
            emit8(it->second.second);
            return;
        }
        if (mnemonic == "sahf") {
            if (!ops.empty()) fail("'sahf' takes no operand");
            emit8(0x9E);
            return;
        }
        // x87 memory-operand forms: opcode byte + ModRM(+disp32), exactly like the integer
        // instructions above via emitModRMMem() - only the (opcode, reg-field) pair differs
        // per mnemonic, and per the operand's own "dword"/"qword" size word (m32real/m32int
        // vs m64real - see docs/platforms.md's `i386` entry and Operand::MemSize's own
        // comment). `reg` here is the x87 opcode's own sub-opcode extension (what a real x87
        // disassembler calls "/0".."/7"), not a general-purpose register.
        static const std::unordered_map<std::string, std::pair<uint8_t, uint8_t>> x87Mem32 = {
            {"fadd", {0xD8, 0}}, {"fmul", {0xD8, 1}}, {"fcomp", {0xD8, 3}}, {"fsub", {0xD8, 4}},
            {"fsubr", {0xD8, 5}}, {"fdiv", {0xD8, 6}}, {"fdivr", {0xD8, 7}},
            {"fld", {0xD9, 0}}, {"fst", {0xD9, 2}}, {"fstp", {0xD9, 3}},
            {"fild", {0xDB, 0}}, {"fistp", {0xDB, 3}},
        };
        static const std::unordered_map<std::string, std::pair<uint8_t, uint8_t>> x87Mem64 = {
            {"fadd", {0xDC, 0}}, {"fmul", {0xDC, 1}}, {"fcomp", {0xDC, 3}}, {"fsub", {0xDC, 4}},
            {"fsubr", {0xDC, 5}}, {"fdiv", {0xDC, 6}}, {"fdivr", {0xDC, 7}},
            {"fld", {0xDD, 0}}, {"fst", {0xDD, 2}}, {"fstp", {0xDD, 3}},
            {"fild", {0xDF, 5}},
        };
        // FSTCW/FLDCW: the one x87 memory form that's neither m32 nor m64 - a 2-byte
        // control word, needed only to force round-toward-zero around a float->int
        // conversion (see I386Codegen.cpp's genFloatConvert() comment) since FISTP
        // otherwise rounds per the FPU's own default (round-to-nearest) rather than C's
        // truncating cast semantics.
        if (mnemonic == "fstcw" || mnemonic == "fldcw") {
            const Operand &mem = requireOperand(ops, 0, mnemonic);
            if (mem.kind != Operand::Mem || mem.memSize != Operand::Word) {
                fail("'" + mnemonic + "' needs a 'word' memory operand");
            }
            emit8(0xD9);
            emitModRMMem(mem, mnemonic == "fstcw" ? 7 : 5);
            return;
        }
        if (x87Mem32.count(mnemonic) || x87Mem64.count(mnemonic)) {
            const Operand &mem = requireOperand(ops, 0, mnemonic);
            if (mem.kind != Operand::Mem) fail("'" + mnemonic + "' needs a memory operand");
            bool is64 = mem.memSize == Operand::Qword;
            bool is32 = mem.memSize == Operand::Dword;
            if (!is32 && !is64) fail("'" + mnemonic + "' needs a 'dword' or 'qword' size prefix");
            const auto &table = is64 ? x87Mem64 : x87Mem32;
            auto found = table.find(mnemonic);
            if (found == table.end()) {
                fail("'" + mnemonic + "' has no " + std::string(is64 ? "qword" : "dword") + " form");
            }
            emit8(found->second.first);
            emitModRMMem(mem, found->second.second);
            return;
        }
        // --- i486-only instructions, gated behind allowI486_ (assembleI486()/
        // assembleI486Object()/assembleI486DebugMap()) so --target=i386 keeps rejecting
        // them exactly as a real i386 chip would reject the opcode. See I386Assembler.h's
        // own comment for the full list.
        if (mnemonic == "bswap" || mnemonic == "xadd" || mnemonic == "cmpxchg" || mnemonic == "invd" ||
            mnemonic == "wbinvd" || mnemonic == "invlpg") {
            if (!allowI486_) fail("'" + mnemonic + "' is an i486 instruction - not available for --target=i386");
            if (mnemonic == "invd" || mnemonic == "wbinvd") {
                if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
                emit8(0x0F);
                emit8(mnemonic == "invd" ? 0x08 : 0x09);
                return;
            }
            if (mnemonic == "bswap") {
                // 0F C8+rd: register-only, no ModRM, and only ever the full 32-bit form (no
                // 8/16-bit BSWAP exists on real hardware) - requireReg() alone doesn't check
                // that, since `al`/`ax`/`cl` otherwise share a plain register's own index.
                const Operand &reg = requireOperand(ops, 0, mnemonic);
                if (reg.is8 || reg.is16) fail("'bswap' needs a 32-bit register");
                uint8_t r = requireReg(reg, mnemonic);
                emit8(0x0F);
                emit8(static_cast<uint8_t>(0xC8 | r));
                return;
            }
            if (mnemonic == "invlpg") {
                // 0F 01 /7: invalidates the TLB entry for the page at a memory operand.
                const Operand &mem = requireOperand(ops, 0, mnemonic);
                if (mem.kind != Operand::Mem) fail("'invlpg' needs a memory operand");
                emit8(0x0F);
                emit8(0x01);
                emitModRMMem(mem, 7);
                return;
            }
            // xadd/cmpxchg r/m32,r32: 0F C1 /r and 0F B1 /r. The destination (first operand)
            // is the r/m side, exactly like the existing "mov"/"add" dst,src convention. Only
            // the 32-bit register forms are supported here - see "bswap"'s own comment above
            // on why is8/is16 need an explicit check on top of requireReg().
            const Operand &dst = requireOperand(ops, 0, mnemonic);
            const Operand &srcOp = requireOperand(ops, 1, mnemonic);
            if (srcOp.is8 || srcOp.is16) fail("'" + mnemonic + "' needs a 32-bit source register");
            uint8_t src = requireReg(srcOp, mnemonic);
            uint8_t opcode = mnemonic == "xadd" ? 0xC1 : 0xB1;
            emit8(0x0F);
            emit8(opcode);
            if (dst.kind == Operand::Reg) {
                if (dst.is8 || dst.is16) fail("'" + mnemonic + "' needs a 32-bit destination register");
                emit8(static_cast<uint8_t>(0xC0 | (src << 3) | dst.reg));
                return;
            }
            if (dst.kind == Operand::Mem && dst.memSize == Operand::None) {
                emitModRMMem(dst, src);
                return;
            }
            fail("'" + mnemonic + "': destination must be a 32-bit register or memory operand");
        }
        // --- i586-only instructions, gated behind allowI586_ (assembleI586()/
        // assembleI586Object()/assembleI586DebugMap()) so --target=i386 and --target=i486
        // keep rejecting them exactly as a real 386/486 chip would reject the opcode. See
        // I386Assembler.h's own comment for the full list.
        if (mnemonic == "cpuid" || mnemonic == "rdtsc" || mnemonic == "rdmsr" || mnemonic == "wrmsr" ||
            mnemonic == "cmpxchg8b") {
            if (!allowI586_) fail("'" + mnemonic + "' is an i586 instruction - not available for --target=" +
                                   (allowI486_ ? "i486" : "i386"));
            if (mnemonic == "cpuid" || mnemonic == "rdtsc" || mnemonic == "rdmsr" || mnemonic == "wrmsr") {
                if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
                static const std::unordered_map<std::string, uint8_t> simpleOf = {
                    {"cpuid", 0xA2}, {"rdtsc", 0x31}, {"rdmsr", 0x32}, {"wrmsr", 0x30},
                };
                emit8(0x0F);
                emit8(simpleOf.at(mnemonic));
                return;
            }
            // cmpxchg8b [m64]: 0F C7 /1 - compares EDX:EAX against the 8-byte memory
            // operand, no register form exists for this instruction.
            const Operand &mem = requireOperand(ops, 0, mnemonic);
            if (mem.kind != Operand::Mem) fail("'cmpxchg8b' needs a memory operand");
            emit8(0x0F);
            emit8(0xC7);
            emitModRMMem(mem, 1);
            return;
        }
        fail("unsupported instruction '" + mnemonic + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
    bool allowI486_;
    bool allowI586_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kI386CoffMachine;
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

std::string assembleI386(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleI386DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleI386Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assembleI486(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false, /*allowI486=*/true);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleI486DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal, /*allowI486=*/true);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleI486Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true, /*allowI486=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assembleI586(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false, /*allowI486=*/false, /*allowI586=*/true);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleI586DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal, /*allowI486=*/false, /*allowI586=*/true);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleI586Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true, /*allowI486=*/false, /*allowI586=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
