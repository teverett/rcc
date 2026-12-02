#include "M6502Assembler.h"

#include <algorithm>
#include <cstdint>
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

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("M6502Assembler: " + msg); }

// --- Parsing, via the one shared grammar/rccasm/RccAsm.g4 -----------------------
// A Syllable is a signed sum term: a number, a symbol, or a parenthesized
// group. No register syntax exists in this dialect.

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, DbLo, DbHi, Times, Instr, DebugLine } kind = None;
    std::string equateName;                         // Equate
    std::vector<std::vector<Syllable>> exprList;     // Equate (1)/Org (1)/Db/DbLo/DbHi (N)/Times' inner db (1)
    std::string mnemonic;                             // Instr
    std::vector<std::vector<Syllable>> operands;      // Instr
    std::vector<Syllable> timesCount;                  // Times
    std::string innerMnemonic;                          // Times: the inner mnemonic (always "db")
    int debugLine = 0;                                   // DebugLine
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

// A pending fixup, turned into a real ObjRelocation once assembly is done.
// `kind` is one of `kM6502RelocAbs16`/`...Lo`/`...Hi`.
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

class ThrowingErrorListener : public antlr4::BaseErrorListener {
   public:
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t line, size_t col, const std::string &msg,
                      std::exception_ptr) override {
        fail(std::to_string(line) + ":" + std::to_string(col) + ": " + msg);
    }
};

std::vector<Syllable> buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed memory operands aren't part of this target's dialect");
    return exprToSyllables(ctx->expr());
}

Line buildLine(RccAsmParser::LineContext *ctx) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        line.kind = Line::None;
        return line;
    }
    // A compile-time symbol=value binding, independent of the location
    // counter - used for the fixed zero-page pseudo-registers.
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        line.exprList.push_back(exprToSyllables(assign->rhs));
        return line;
    }
    // `'@' addr` placement (M6502Codegen.cpp's emitPlacement()): pads forward to
    // a byte offset from the current `org` via `times (addr-($-$$)) db 0`,
    // matching the 8086 backend's own placement idiom (see I8086Assembler.cpp).
    if (auto *times = dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        line.kind = Line::Times;
        line.timesCount = exprToSyllables(times->count);
        line.innerMnemonic = toLower(times->mnemonic->getText());
        if (line.innerMnemonic != "db") fail("'times' only supports a 'db' body in this dialect");
        for (auto *op : times->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "db") {
        line.kind = Line::Db;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    // `dblo`/`dbhi`: the low/high byte of a 16-bit expression (e.g. a
    // label's address), for a dispatch-table element naming a
    // function/global directly - resolved the same way as
    // `ldai`/`ldai_hi`'s immediate operand (see emitImmLow/High below).
    if (mnemonic == "dblo" || mnemonic == "dbhi") {
        line.kind = mnemonic == "dblo" ? Line::DbLo : Line::DbHi;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    // "__line N" is a debug-map-only pseudo-op (see M6502Codegen.cpp's own
    // emitSourceLine(), and Pdp7Assembler.cpp's identical "__line"
    // interception, which this mirrors) - not a real 6502 instruction, so
    // it's intercepted here the same way "org"/"db"/"dblo"/"dbhi" are.
    // Emits no byte and doesn't advance `offset_`; Assembler::processLine()
    // just records (current address, N) into debugLines_ when it sees one.
    if (mnemonic == "__line") {
        if (instr->operand().size() != 1) fail("__line takes exactly one bare non-negative number");
        std::vector<Syllable> syls = buildOperand(instr->operand(0));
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

// --- Two-pass assembly ----------------------------------------------------
//
// Every instruction's size is fixed by its mnemonic alone, so both passes
// run identical encoding logic. `labels_` isn't reset between passes: pass
// 1 already resolves every value correctly; pass 2 just re-derives the
// same bindings and this time emits bytes.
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
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N"
    // pseudo-op (see Line::DebugLine), in program order - which is also
    // address order, same as Pdp7Assembler.cpp's own debugLines().
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        equateNames_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        for (const auto &line : lines) processLine(line);
    }

    // A label and an Equate both bind a name: a label's value is the
    // current location; an Equate's is its expression's value now.
    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                // An Equate is a fixed compile-time constant, not a real
                // address, so it must never get a `..` base-shift relocation
                // (see resolveSyllable()) - tracked here to tell them apart.
                equateNames_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emitByteOperand(e);
                return;
            case Line::DbLo:
                for (const auto &e : line.exprList) emitImmLow(e);
                return;
            case Line::DbHi:
                for (const auto &e : line.exprList) emitImmHigh(e);
                return;
            case Line::Times: {
                uint32_t count = evalExpr(line.timesCount);
                // A negative "times (addr-($-$$))" count wraps to a huge uint32_t -
                // reject it rather than silently emitting megabytes of padding
                // (it means `addr` is behind the current position already).
                if (count > 0x10000) fail("'@' placement address is before the current position");
                uint32_t v = line.exprList.empty() ? 0 : evalExpr(line.exprList.at(0));
                for (uint32_t i = 0; i < count; i++) emit8(static_cast<uint8_t>(v));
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

    // In object mode (`allowExternal_`), any local address reference -
    // not just an external symbol - needs a relocation. `localName`, when
    // given, additionally captures a found-locally symbol's own name (see
    // emitImmLow()/emitImmHigh()'s own comment for why they, alone among
    // this assembler's emit* helpers, need it).
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr, std::string *localName = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress);
            if (wasExternal && externalName) *externalName = syl.text;
            if (wasLocalAddress && needsBaseShift) *needsBaseShift = true;
            if (wasLocalAddress && localName) *localName = syl.text;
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
        // `$`/`$$`: the current location / the current `org` base - only
        // meaningful inside a `times (addr-($-$$))` placement-padding count.
        if (syl.text == "$") return orgBase_ + offset_;
        if (syl.text == "$$") return orgBase_;
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && wasLocalAddress && !equateNames_.count(syl.text)) *wasLocalAddress = true;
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

    // --- byte emission --------------------------------------------

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }

    // `db`'s operand must fit in a byte; unlike the other emit* helpers,
    // an out-of-range value here is a hard error.
    void emitByteOperand(const std::vector<Syllable> &e) {
        uint32_t v = evalExpr(e);
        if (stage_ == 2 && v > 0xFF) fail("'db' value doesn't fit in a byte");
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // Absolute addressing's 2-byte little-endian operand (full 16-bit
    // value, no range check): covers jsr/jmp and every absolute operand.
    void emitAbsOperand(const std::vector<Syllable> &e) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..", kM6502RelocAbs16});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kM6502RelocAbs16});
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // `ldai`/`adci`/`andi`/`eori`/`ldyi`/`ldxi` immediate operand, and `dblo`'s data
    // byte: the LOW byte of the resolved value - equivalent to a real
    // assembler's `#<label` low-byte operator, spelled as a plain mnemonic.
    //
    // A locally-defined symbol (`needsBaseShift`) is relocated by NAME here,
    // not via the generic ".." same-object shift `emitAbsOperand()` uses -
    // deliberately, not an oversight: GenericLinker.cpp's ".." patch applies
    // the object's own base-shift to this low byte and the matching
    // `emitImmHigh()` call's high byte as two independent 8-bit additions,
    // with no way to carry the low byte's overflow into the high byte (they
    // aren't even adjacent bytes of one field - `adci`/`adci_hi` are two
    // separate instructions). Once (local pre-link low byte + shift's own
    // low byte) >= 256, the resulting address comes out exactly 0x100 low -
    // confirmed by direct reproduction (src/rt/apple2/'s ProDOS wrappers hit
    // this; see docs/known-bugs.md). Relocating by name instead reuses
    // GenericLinker's `globalSymbols` lookup, which holds each symbol's
    // already-fully-resolved final address (a single correct integer
    // addition, not a byte-split one) - the same reason an actually-
    // external reference was never affected by this bug.
    void emitImmLow(const std::vector<Syllable> &e) {
        std::string externalName, localName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift, &localName);
        // Only a bare `label` operand (one syllable, no "+n"/"-n" adjustment)
        // takes the by-name fix below - an adjusted expression (e.g.
        // `Lret-1`, used elsewhere for a manually-computed return address)
        // keeps the plain local value this function already has in `v` and
        // the old ".." relocation, since there's no way to carry a residual
        // adjustment through a by-name relocation here.
        bool bareLocalLabel = needsBaseShift && e.size() == 1 && e[0].sign != '-';
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift && !bareLocalLabel) relocations_.push_back({offset_, "..", kM6502RelocAbs16Lo});
            if (bareLocalLabel) externalName = localName;
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kM6502RelocAbs16Lo});
        }
        emit8(static_cast<uint8_t>(bareLocalLabel ? 0 : (v & 0xFF)));
    }
    // `ldai_hi`/`adci_hi` immediate operand and `dbhi`'s data byte: the
    // HIGH byte of the resolved value (a real assembler's `#>label`). See
    // emitImmLow()'s own comment for why a local symbol is relocated by
    // name here instead of via ".. "'s same-object shift.
    void emitImmHigh(const std::vector<Syllable> &e) {
        std::string externalName, localName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift, &localName);
        // See emitImmLow()'s own comment on `bareLocalLabel`.
        bool bareLocalLabel = needsBaseShift && e.size() == 1 && e[0].sign != '-';
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift && !bareLocalLabel) relocations_.push_back({offset_, "..", kM6502RelocAbs16Hi});
            if (bareLocalLabel) externalName = localName;
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kM6502RelocAbs16Hi});
        }
        emit8(static_cast<uint8_t>(bareLocalLabel ? 0 : ((v >> 8) & 0xFF)));
    }
    // `ldaind`/`staind` operand: zero-page indirect-indexed addressing is
    // only legal for an address that fits in zero page.
    void emitZpOperand(const std::vector<Syllable> &e) {
        uint32_t v = evalExpr(e);
        if (stage_ == 2 && v > 0xFF) fail("indirect-indexed operand must be a zero-page address");
        emit8(static_cast<uint8_t>(v & 0xFF));
    }
    // A branch's signed rel8 operand. safeBranch() guarantees every branch
    // targets the very next instruction, so out-of-range here is a bug.
    void emitBranchOperand(const std::vector<Syllable> &target) {
        uint32_t endAddr = orgBase_ + offset_ + 1;  // this field is 1 byte, right after the opcode already emitted
        uint32_t targetAddr = evalExpr(target);
        int32_t rel = static_cast<int32_t>(targetAddr) - static_cast<int32_t>(endAddr);
        if (stage_ == 2 && (rel < -128 || rel > 127)) {
            fail("internal: branch target out of range - safeBranch() should have prevented this");
        }
        emit8(static_cast<uint8_t>(static_cast<int8_t>(rel)));
    }

    // Recognizes a bare `x`/`y` second operand, selecting absolute,X/absolute,Y
    // addressing - returns 0 for anything else (a signed syllable, a group, a
    // number, or an identifier other than x/y).
    static char indexRegister(const std::vector<Syllable> &op) {
        if (op.size() != 1 || op[0].sign != 0 || op[0].kind != SylKind::Symbol) return 0;
        std::string t = toLower(op[0].text);
        if (t == "x") return 'x';
        if (t == "y") return 'y';
        return 0;
    }

    // The full instruction vocabulary M6502Codegen.cpp emits, plus `ldxi`
    // (immediate LDX, e.g. the IOCB number src/rt/atari400/ passes to CIO) and
    // `ldxi_hi`/`ldyi_hi` (the high-byte counterparts of `ldai_hi`, for
    // loading the low/high halves of a label's address into X/Y - the
    // register pair every MOS call that takes a block address needs, e.g.
    // src/rt/bbc/'s own OSWORD/OSFILE/OSFIND wrappers: X = `ldxi label`
    // (already the low byte via immLow below), Y = `ldyi_hi label`) - plus
    // absolute-addressing `ldx`/`ldy` (real opcodes $AE/$AC, in the
    // `absolute` map below), added for the one case none of that covers:
    // a MOS call needing a genuinely *dynamic* byte (not a compile-time
    // constant or a label's own address) in X or Y, e.g. OSBGET/OSBPUT/
    // OSFIND's own file handle, which the caller only learns at run time
    // from OSFIND's own return value in A - staged through an ordinary
    // global (`sta`) and loaded back with `ldy label` (also a natural
    // symmetry fix: `lda`/`sta` already had absolute addressing, `ldx`/
    // `ldy` didn't). Plus absolute `sty`/`stx` (real opcodes $8C/$8E), for
    // an OS routine that returns its result in Y or X rather than A: the
    // Apple II Monitor ROM's PREAD (src/rt/apple2/'s `a2_pread()`) and the
    // BBC Micro's OSBYTE calls (src/rt/bbc/). Plus the rest of the legal NMOS 6502
    // opcode map: every remaining implied instruction, BIT/CMP/CPX/CPY and their
    // immediate forms, accumulator-mode shifts (`asla`/`lsra`/`rola`/`rora`),
    // absolute,X/absolute,Y indexing (a bare trailing `x`/`y` operand - the
    // comma-separated second operand the shared grammar already supports, see
    // RccAsm.g4's `instrStmt`), (zp,X)/(zp),Y indexed addressing for the ALU ops,
    // and zero-page addressing via a distinct `...zp` mnemonic (`ldazp`/`stazp`/
    // etc., indexed the same way as `lda`/`sta` with a trailing `, x`/`, y`
    // operand) rather than auto-selecting zero-page vs. absolute by the
    // operand's value: every target's two-pass assembly relies on an
    // instruction's size being fixed by its mnemonic alone, independent of the
    // operand's value, so plain `lda`/`sta`/etc. always emit the 3-byte absolute
    // form regardless of the address - only the `zp` mnemonics emit the 2-byte
    // zero-page form.
    void encodeInstr(const std::string &mnemonic, const std::vector<std::vector<Syllable>> &ops) {
        auto one = [&]() -> const std::vector<Syllable> & {
            if (ops.size() != 1) fail("'" + mnemonic + "' needs exactly one operand");
            return ops[0];
        };
        static const std::unordered_map<std::string, uint8_t> implied = {
            {"rts", 0x60}, {"clc", 0x18}, {"sec", 0x38}, {"pha", 0x48}, {"pla", 0x68}, {"cli", 0x58}, {"sei", 0x78},
            {"brk", 0x00}, {"cld", 0xD8}, {"clv", 0xB8}, {"dex", 0xCA}, {"dey", 0x88}, {"inx", 0xE8}, {"iny", 0xC8},
            {"nop", 0xEA}, {"php", 0x08}, {"plp", 0x28}, {"rti", 0x40}, {"sed", 0xF8}, {"tax", 0xAA}, {"tay", 0xA8},
            {"tsx", 0xBA}, {"txa", 0x8A}, {"txs", 0x9A}, {"tya", 0x98},
            {"asla", 0x0A}, {"lsra", 0x4A}, {"rola", 0x2A}, {"rora", 0x6A},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emit8(it->second);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> absolute = {
            {"lda", 0xAD}, {"sta", 0x8D}, {"adc", 0x6D}, {"sbc", 0xED}, {"and", 0x2D}, {"ora", 0x0D}, {"eor", 0x4D},
            {"asl", 0x0E}, {"lsr", 0x4E}, {"rol", 0x2E}, {"ror", 0x6E}, {"inc", 0xEE}, {"dec", 0xCE},
            {"ldx", 0xAE}, {"ldy", 0xAC}, {"sty", 0x8C}, {"stx", 0x8E},
            {"cmp", 0xCD}, {"cpx", 0xEC}, {"cpy", 0xCC}, {"bit", 0x2C},
            {"jmp", 0x4C}, {"jsr", 0x20},
            // Real opcode $6C, JMP indirect: operand is the address of a
            // two-byte cell holding the jump target.
            {"jmpi", 0x6C},
        };
        // Absolute,X / absolute,Y: `mnemonic addr, x` / `mnemonic addr, y`, the second
        // operand a bare `x`/`y` identifier (see indexRegister() below).
        static const std::unordered_map<std::string, uint8_t> absX = {
            {"ora", 0x1D}, {"and", 0x3D}, {"eor", 0x5D}, {"adc", 0x7D}, {"sbc", 0xFD}, {"cmp", 0xDD},
            {"asl", 0x1E}, {"rol", 0x3E}, {"lsr", 0x5E}, {"ror", 0x7E},
            {"sta", 0x9D}, {"lda", 0xBD}, {"ldy", 0xBC}, {"dec", 0xDE}, {"inc", 0xFE},
        };
        static const std::unordered_map<std::string, uint8_t> absY = {
            {"ora", 0x19}, {"and", 0x39}, {"eor", 0x59}, {"adc", 0x79}, {"sbc", 0xF9}, {"cmp", 0xD9},
            {"sta", 0x99}, {"lda", 0xB9}, {"ldx", 0xBE},
        };
        // Zero page, zero page,X and zero page,Y: `ldazp`/`stazp`/etc., optionally with a
        // trailing `, x`/`, y` operand - a distinct mnemonic from the absolute forms above
        // (see this function's own header comment for why), one byte narrower and one zero-
        // page-boundary assumption away from them: `emitZpOperand()` rejects an address that
        // doesn't fit in a byte.
        static const std::unordered_map<std::string, uint8_t> zp = {
            {"ora", 0x05}, {"and", 0x25}, {"eor", 0x45}, {"adc", 0x65}, {"sta", 0x85}, {"lda", 0xA5},
            {"cmp", 0xC5}, {"sbc", 0xE5}, {"asl", 0x06}, {"rol", 0x26}, {"lsr", 0x46}, {"ror", 0x66},
            {"stx", 0x86}, {"ldx", 0xA6}, {"dec", 0xC6}, {"inc", 0xE6}, {"bit", 0x24},
            {"sty", 0x84}, {"ldy", 0xA4}, {"cpx", 0xE4}, {"cpy", 0xC4},
        };
        static const std::unordered_map<std::string, uint8_t> zpX = {
            {"ora", 0x15}, {"and", 0x35}, {"eor", 0x55}, {"adc", 0x75}, {"sta", 0x95}, {"lda", 0xB5},
            {"cmp", 0xD5}, {"sbc", 0xF5}, {"asl", 0x16}, {"rol", 0x36}, {"lsr", 0x56}, {"ror", 0x76},
            {"dec", 0xD6}, {"inc", 0xF6}, {"ldy", 0xB4}, {"sty", 0x94},
        };
        static const std::unordered_map<std::string, uint8_t> zpY = {
            {"ldx", 0xB6}, {"stx", 0x96},
        };
        bool isZp = mnemonic.size() > 2 && mnemonic.compare(mnemonic.size() - 2, 2, "zp") == 0;
        std::string zpBase = isZp ? mnemonic.substr(0, mnemonic.size() - 2) : "";
        if (ops.size() == 2) {
            char reg = indexRegister(ops[1]);
            if (reg == 0) fail("'" + mnemonic + "'s second operand must be a bare 'x' or 'y'");
            if (isZp) {
                const auto &table = reg == 'x' ? zpX : zpY;
                auto it = table.find(zpBase);
                if (it == table.end()) fail("'" + mnemonic + "' has no zero page," + std::string(1, reg) + " addressing mode");
                emit8(it->second);
                emitZpOperand(ops[0]);
                return;
            }
            const auto &table = reg == 'x' ? absX : absY;
            auto it = table.find(mnemonic);
            if (it == table.end()) fail("'" + mnemonic + "' has no absolute," + std::string(1, reg) + " addressing mode");
            emit8(it->second);
            emitAbsOperand(ops[0]);
            return;
        }
        if (isZp) {
            auto it = zp.find(zpBase);
            if (it == zp.end()) fail("unsupported instruction '" + mnemonic + "'");
            emit8(it->second);
            emitZpOperand(one());
            return;
        }
        if (auto it = absolute.find(mnemonic); it != absolute.end()) {
            emit8(it->second);
            emitAbsOperand(one());
            return;
        }
        static const std::unordered_map<std::string, uint8_t> immLow = {
            {"ldai", 0xA9}, {"ldyi", 0xA0}, {"ldxi", 0xA2}, {"adci", 0x69}, {"andi", 0x29}, {"eori", 0x49},
            {"orai", 0x09}, {"sbci", 0xE9}, {"cmpi", 0xC9}, {"cpxi", 0xE0}, {"cpyi", 0xC0},
        };
        if (auto it = immLow.find(mnemonic); it != immLow.end()) {
            emit8(it->second);
            emitImmLow(one());
            return;
        }
        static const std::unordered_map<std::string, uint8_t> immHigh = {
            {"ldai_hi", 0xA9},
            {"adci_hi", 0x69},
            {"ldxi_hi", 0xA2},
            {"ldyi_hi", 0xA0},
            {"orai_hi", 0x09},
            {"sbci_hi", 0xE9},
            {"cmpi_hi", 0xC9},
            {"cpxi_hi", 0xE0},
            {"cpyi_hi", 0xC0},
        };
        if (auto it = immHigh.find(mnemonic); it != immHigh.end()) {
            emit8(it->second);
            emitImmHigh(one());
            return;
        }
        // (zp),Y - `ldaind`/`staind` predate the rest of this group and keep their
        // shorter name; the ALU ops added alongside them spell it out as `...indy`.
        static const std::unordered_map<std::string, uint8_t> indY = {
            {"ldaind", 0xB1},
            {"staind", 0x91},
            {"oraindy", 0x11}, {"andindy", 0x31}, {"eorindy", 0x51},
            {"adcindy", 0x71}, {"cmpindy", 0xD1}, {"sbcindy", 0xF1},
        };
        if (auto it = indY.find(mnemonic); it != indY.end()) {
            emit8(it->second);
            emitZpOperand(one());
            return;
        }
        // (zp,X).
        static const std::unordered_map<std::string, uint8_t> indX = {
            {"ldaindx", 0xA1}, {"staindx", 0x81}, {"oraindx", 0x01}, {"andindx", 0x21},
            {"eorindx", 0x41}, {"adcindx", 0x61}, {"cmpindx", 0xC1}, {"sbcindx", 0xE1},
        };
        if (auto it = indX.find(mnemonic); it != indX.end()) {
            emit8(it->second);
            emitZpOperand(one());
            return;
        }
        static const std::unordered_map<std::string, uint8_t> branch = {
            {"beq", 0xF0}, {"bne", 0xD0}, {"bcs", 0xB0}, {"bcc", 0x90},
            {"bmi", 0x30}, {"bpl", 0x10}, {"bvc", 0x50}, {"bvs", 0x70},
        };
        if (auto it = branch.find(mnemonic); it != branch.end()) {
            emit8(it->second);
            emitBranchOperand(one());
            return;
        }
        fail("unsupported instruction '" + mnemonic + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equateNames_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a, uint16_t machineType) {
    ObjectFile obj;
    obj.machineType = machineType;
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
// handling, since `labels()` already holds plain final addresses for a
// whole-program `org <realBase>` compile). `symbols` is the exact
// (label, isFunc) list M6502Codegen.cpp's own debugSymbols_ collects, not
// a prefix guess over every label this assembler ever sees.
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

std::string assembleM6502(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

ObjectFile assembleM6502Object(const std::string &asmText, uint16_t machineType) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler, machineType);
}

std::string assembleM6502DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
