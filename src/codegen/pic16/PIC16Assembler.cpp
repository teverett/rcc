#include "PIC16Assembler.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"

namespace rcc {

namespace {

// `msg` without the "PIC16Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("PIC16Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// A value as written in the source: a negative expression is shown signed rather than as its
// 32-bit wrapped form.
std::string shown(uint32_t v) {
    auto s = static_cast<int32_t>(v);
    return s < 0 ? std::to_string(s) : std::to_string(v);
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 -----------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, OrgRam, Res, Instr, DebugLine } kind = None;
    std::vector<Syllable> rhs;  // Equate / Org / OrgRam / Res's own single expr
    std::string mnemonic;       // Instr
    std::vector<std::vector<Syllable>> operands;
    int debugLine = 0;  // DebugLine
    int srcLine = 0;    // C source line inside an asm block, else 0
    std::string text;   // the statement's own text, for error messages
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

std::vector<Syllable> buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed memory operands aren't part of this target's dialect - PIC16 file-register "
                               "access always names the register directly (optionally via FSR/INDF), never a "
                               "bracketed symbol");
    return exprToSyllables(ctx->expr());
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
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.labels.push_back(assign->IDENT()->getText());
        line.rhs = exprToSyllables(assign->expr());
        return line;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        fail("'times' isn't part of this target's dialect");
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org" || mnemonic == "orgram") {
        line.kind = mnemonic == "org" ? Line::Org : Line::OrgRam;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'" + mnemonic + "' needs a plain address operand");
        line.rhs = exprToSyllables(instr->operand(0)->expr());
        return line;
    }
    if (mnemonic == "res") {
        line.kind = Line::Res;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'res' needs a plain count operand");
        line.rhs = exprToSyllables(instr->operand(0)->expr());
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op - not a real instruction, so
    // it's intercepted here the same way "org"/"res" are. Emits no word and
    // doesn't advance the running address; Assembler::processLine() just
    // records (current address, N) into debugLines_ when it sees one.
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

std::optional<std::string> asBareIdent(const std::vector<Syllable> &operand) {
    if (operand.size() != 1) return std::nullopt;
    const Syllable &s = operand[0];
    if (s.sign != 0 || s.kind != SylKind::Symbol) return std::nullopt;
    return toLower(s.text);
}

// A pending fixup assemblePIC16Object() turns into a real ObjRelocation
// once assembly is done.
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

// --- Two-pass assembly ----------------------------------------------------
// Code space (program memory, one word per instruction) and data space
// (file registers, byte-addressed) are separate address spaces on this
// Harvard target: `codeOffset_`/`ramOffset_` are never the same counter,
// and `res`/`orgram` never touch `words_`.
class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    void run(const std::vector<Line> &lines) {
        // Classified once up front, independently of either pass: the
        // fixed-pseudo-register equates and res-declared locals/params are
        // a trailer appended after every referencing function body, so
        // classifying lazily would misclassify earlier references.
        classifyLabels(lines);
        stage_ = 1;
        pass(lines);
        // Checked before pass 2, whose GOTO/CALL range errors an oversized
        // program would otherwise trip first.
        if (!allowExternal_) checkProgramSize(codeOffset_);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint16_t> &words() const { return words_; }
    // Packs two little-endian bytes per cell, matching toIntelHex()'s
    // on-disk shape and ObjectFile::textBytes.
    std::vector<uint8_t> bytes() const {
        std::vector<uint8_t> out;
        out.reserve(words_.size() * 2);
        for (uint16_t w : words_) {
            out.push_back(static_cast<uint8_t>(w & 0xFF));
            out.push_back(static_cast<uint8_t>((w >> 8) & 0xFF));
        }
        return out;
    }
    uint32_t dataSize() const { return ramOffset_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N"
    // pseudo-op (see Line::DebugLine), in program order - which is also
    // address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    const std::unordered_set<std::string> &equateNames() const { return equateNames_; }
    const std::unordered_set<std::string> &dataLabelNames() const { return dataLabelNames_; }

   private:
    // A compile-time equate (fixed pseudo-registers or SFR names) is the
    // same value in every object regardless of where it's linked, so it
    // never needs a ".."/"..d" base-shift relocation. A `res` label is a
    // real global/local/param's data-space address.
    void classifyLabels(const std::vector<Line> &lines) {
        for (const auto &line : lines) {
            if (line.kind == Line::Equate) {
                equateNames_.insert(line.labels.back());
            } else if (line.kind == Line::Res) {
                for (const auto &lbl : line.labels) dataLabelNames_.insert(lbl);
            }
        }
    }

    void pass(const std::vector<Line> &lines) {
        words_.clear();
        relocations_.clear();
        debugLines_.clear();
        codeOffset_ = 0;
        ramOffset_ = 0;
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
        switch (line.kind) {
            case Line::None:
                for (const auto &lbl : line.labels) labels_[lbl] = codeOffset_;
                return;
            case Line::Equate:
                labels_[line.labels.back()] = evalExpr(line.rhs);
                return;
            case Line::Org:
                for (const auto &lbl : line.labels) labels_[lbl] = codeOffset_;
                codeOffset_ = evalExpr(line.rhs);
                return;
            case Line::OrgRam:
                for (const auto &lbl : line.labels) labels_[lbl] = codeOffset_;
                ramOffset_ = evalExpr(line.rhs);
                return;
            case Line::Res: {
                for (const auto &lbl : line.labels) labels_[lbl] = ramOffset_;
                uint32_t count = evalExpr(line.rhs);
                ramOffset_ += count;
                // This bound only applies in whole-program mode, where
                // `orgram` starts at `kPIC16RamBase` so `ramOffset_` is
                // already a real file-register address; in object mode
                // PIC16LinkerFactory.cpp checks the linked layout
                // instead.
                if (stage_ == 2 && !allowExternal_ && ramOffset_ > kPIC16RamEnd) {
                    fail("file-register space exhausted (PIC16F84A-class GPR bank is 0x0C-0x4F, 68 bytes) - program "
                         "needs too many globals/locals/temporaries for this target");
                }
                return;
            }
            case Line::Instr:
                for (const auto &lbl : line.labels) labels_[lbl] = codeOffset_;
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                // No word emitted, `codeOffset_` untouched - this marker
                // just attributes whatever address the NEXT real
                // instruction lands at to a source line, same as a label
                // would.
                if (stage_ == 2) debugLines_.push_back({codeOffset_, line.debugLine});
                return;
        }
    }

    // Any local address reference, not just an external one, needs a
    // relocation here once `allowExternal_` is set; the caller
    // (controlAddr() for code, fileAddr()/literal8() for data) decides
    // which pseudo-symbol/relocation kind the result turns into.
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
            bool isHex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
            unsigned long long v = 0;
            try {
                v = isHex ? std::stoull(t.substr(2), nullptr, 16) : std::stoull(t);
            } catch (const std::exception &) {
                fail("number '" + t + "' isn't a valid constant");
            }
            if (v > 0xFFFFFFFFull) fail("number '" + t + "' is too large");
            return static_cast<uint32_t>(v);
        }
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

    // Byte offset of the word about to be emitted (ObjectFile values are
    // always byte offsets, but `codeOffset_` counts words).
    uint32_t byteOffset() const { return codeOffset_ * 2; }

    // Each word lands at `codeOffset_`, so `org` moves where code goes; a
    // gap it skips is filled with 0x3FFF, the erased program-memory value.
    void emitWord(uint16_t w) {
        if (codeOffset_ < words_.size()) {
            fail("'org' moved the code address back over already-assembled code (word " + std::to_string(codeOffset_) +
                 ")");
        }
        words_.resize(codeOffset_, 0x3FFF);
        words_.push_back(w);
        codeOffset_ += 1;
    }

    const std::vector<Syllable> &operandAt(const std::vector<std::vector<Syllable>> &ops, size_t i,
                                            const std::string &mnemonic, size_t wantCount) {
        if (ops.size() != wantCount) {
            fail("'" + mnemonic + "' needs exactly " + std::to_string(wantCount) + " operand(s)");
        }
        return ops[i];
    }

    // The "d" destination-select bit shared by every f,d ALU instruction:
    // 0 means result to W, 1 means result back to f.
    // 0 or 1 may also be written numerically, as the manual's d ∈ [0,1] does.
    uint8_t destBit(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        auto name = asBareIdent(operand);
        if (name && *name == "w") return 0;
        if (name && *name == "f") return 1;
        if (operand.size() == 1 && operand[0].kind == SylKind::Number && operand[0].sign == 0) {
            uint32_t v = evalExpr(operand);
            if (v <= 1) return static_cast<uint8_t>(v);
        }
        fail("'" + mnemonic + "': destination must be 'w' or 'f' (or 0 or 1)");
    }

    // A data-space (file-register) address - the FD/FB/movwf/clrf
    // family's "f" operand. In object mode a local reference gets a
    // relocation against "..d", an unresolved one against the external
    // name; the field holds only this object's pre-link offset, and the
    // bound check is skipped for such a relocated operand, since
    // PIC16LinkerFactory.cpp checks the linked data layout instead.
    uint8_t fileAddr(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(operand, &externalName, &needsBaseShift);
        bool relocated = needsBaseShift || !externalName.empty();
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({byteOffset(), "..d", kPIC16RelocData});
            if (!externalName.empty()) relocations_.push_back({byteOffset(), externalName, kPIC16RelocData});
        }
        if (stage_ == 2 && !relocated && v > 0x7F) {
            fail("'" + mnemonic + "': file address " + shown(v) +
                 " doesn't fit this target's 7-bit direct-addressing field (0-0x7F)");
        }
        return static_cast<uint8_t>(v & 0x7F);
    }

    uint8_t bitNum(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        uint32_t v = evalExpr(operand);
        if (v > 7) fail("'" + mnemonic + "': bit number " + shown(v) + " must be 0-7");
        return static_cast<uint8_t>(v);
    }

    // An 8-bit literal operand (MOVLW/RETLW/ADDLW/SUBLW/ANDLW/IORLW/
    // XORLW) - usually a plain constant, except when loading a data
    // label's address (`movlw lbl`), patched the same way as fileAddr()'s
    // "f" field. A negative constant down to -128 is its two's-complement
    // byte.
    uint8_t literal8(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(operand, &externalName, &needsBaseShift);
        bool relocated = needsBaseShift || !externalName.empty();
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({byteOffset(), "..d", kPIC16RelocData});
            if (!externalName.empty()) relocations_.push_back({byteOffset(), externalName, kPIC16RelocData});
        }
        auto sv = static_cast<int32_t>(v);
        bool fits = v <= 0xFF || (sv < 0 && sv >= -128);
        if (stage_ == 2 && !relocated && !fits) {
            fail("'" + mnemonic + "': literal " + shown(v) + " doesn't fit in a byte (-128 to 255)");
        }
        return static_cast<uint8_t>(v & 0xFF);
    }

    // GOTO/CALL's 11-bit code-space word-address field, the code-space
    // counterpart of fileAddr(), relocated against ".." via
    // kPIC16RelocGotoCall instead.
    uint16_t controlAddr(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(operand, &externalName, &needsBaseShift);
        bool relocated = needsBaseShift || !externalName.empty();
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({byteOffset(), "..", kPIC16RelocGotoCall});
            if (!externalName.empty()) relocations_.push_back({byteOffset(), externalName, kPIC16RelocGotoCall});
        }
        if (stage_ == 2 && !relocated && v > 0x7FF) {
            fail("'" + mnemonic + "': address " + shown(v) +
                 " is beyond this target's direct 11-bit GOTO/CALL range (0-0x7FF words)");
        }
        return static_cast<uint16_t>(v & 0x7FF);
    }

    // f,d - ADDWF/ANDWF/COMF/DECF/DECFSZ/INCF/INCFSZ/IORWF/MOVF/RLF/
    // RRF/SUBWF/SWAPF/XORWF all share this exact "00 oooo d fffffff"
    // shape.
    void encodeFD(uint16_t base6, const std::vector<std::vector<Syllable>> &ops, const std::string &mnemonic) {
        uint8_t f = fileAddr(operandAt(ops, 0, mnemonic, 2), mnemonic);
        uint8_t d = destBit(operandAt(ops, 1, mnemonic, 2), mnemonic);
        emitWord(static_cast<uint16_t>(base6 | (d << 7) | f));
    }

    // f,b - BCF/BSF/BTFSC/BTFSS's shared "01 oobbb fffffff" shape.
    void encodeFB(uint16_t base6, const std::vector<std::vector<Syllable>> &ops, const std::string &mnemonic) {
        uint8_t f = fileAddr(operandAt(ops, 0, mnemonic, 2), mnemonic);
        uint8_t b = bitNum(operandAt(ops, 1, mnemonic, 2), mnemonic);
        emitWord(static_cast<uint16_t>(base6 | (b << 7) | f));
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<std::vector<Syllable>> &ops) {
        static const std::unordered_map<std::string, uint16_t> implied = {
            {"nop", 0x0000},    {"return", 0x0008}, {"retfie", 0x0009}, {"clrw", 0x0100},
            {"option", 0x0062}, {"sleep", 0x0063},  {"clrwdt", 0x0064},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emitWord(it->second);
            return;
        }

        if (mnemonic == "movwf" || mnemonic == "clrf") {
            uint8_t f = fileAddr(operandAt(ops, 0, mnemonic, 1), mnemonic);
            emitWord(static_cast<uint16_t>((mnemonic == "movwf" ? 0x0080 : 0x0180) | f));
            return;
        }

        static const std::unordered_map<std::string, uint16_t> fdOps = {
            {"addwf", 0x0700}, {"andwf", 0x0500}, {"comf", 0x0900}, {"decf", 0x0300}, {"decfsz", 0x0B00},
            {"incf", 0x0A00},  {"incfsz", 0x0F00}, {"iorwf", 0x0400}, {"movf", 0x0800}, {"rlf", 0x0D00},
            {"rrf", 0x0C00},   {"subwf", 0x0200}, {"swapf", 0x0E00}, {"xorwf", 0x0600},
        };
        if (auto it = fdOps.find(mnemonic); it != fdOps.end()) {
            encodeFD(it->second, ops, mnemonic);
            return;
        }

        static const std::unordered_map<std::string, uint16_t> fbOps = {
            {"bcf", 0x1000}, {"bsf", 0x1400}, {"btfsc", 0x1800}, {"btfss", 0x1C00},
        };
        if (auto it = fbOps.find(mnemonic); it != fbOps.end()) {
            encodeFB(it->second, ops, mnemonic);
            return;
        }

        if (mnemonic == "movlw" || mnemonic == "retlw" || mnemonic == "addlw" || mnemonic == "sublw" ||
            mnemonic == "andlw" || mnemonic == "iorlw" || mnemonic == "xorlw") {
            static const std::unordered_map<std::string, uint16_t> litBase = {
                {"movlw", 0x3000}, {"retlw", 0x3400}, {"iorlw", 0x3800}, {"andlw", 0x3900},
                {"xorlw", 0x3A00}, {"sublw", 0x3C00}, {"addlw", 0x3E00},
            };
            uint8_t k = literal8(operandAt(ops, 0, mnemonic, 1), mnemonic);
            emitWord(static_cast<uint16_t>(litBase.at(mnemonic) | k));
            return;
        }

        // MOVLW with the low/high byte of a code-space label's word
        // address, splitting a function's program-memory address across
        // two literal loads since no single instruction loads it as data.
        // An extern (cross-file) symbol gets a relocation instead of a
        // hard error, same as controlAddr()'s GOTO/CALL case - its field
        // is 0 pre-link (resolveSyllable() never resolves it locally), so
        // the relocation's additive patch has nothing to carry into.
        // Taking the address of a function defined in THIS SAME file
        // under separate compilation still isn't supported: that would
        // need the field's own non-zero pre-link byte plus this object's
        // base to add correctly across the independent lo/hi instruction
        // words, which isn't implemented, so it stays a loud compile
        // error instead of a silently wrong value.
        if (mnemonic == "movlwcl" || mnemonic == "movlwch") {
            std::string externalName;
            bool needsBaseShift = false;
            uint32_t v = evalExpr(operandAt(ops, 0, mnemonic, 1), &externalName, &needsBaseShift);
            if (stage_ == 2 && needsBaseShift) {
                fail("'" + mnemonic + "': taking the address of a function defined in this same file isn't "
                     "supported under separate compilation on this target");
            }
            if (stage_ == 2 && !externalName.empty()) {
                relocations_.push_back({byteOffset(), externalName,
                                        mnemonic == "movlwcl" ? kPIC16RelocCodeLo : kPIC16RelocCodeHi});
            }
            uint8_t k = mnemonic == "movlwcl" ? static_cast<uint8_t>(v & 0xFF) : static_cast<uint8_t>((v >> 8) & 0xFF);
            emitWord(static_cast<uint16_t>(0x3000 | k));
            return;
        }

        // TRIS f: W -> the TRIS register of port f, only for ports A-C (f = 5-7).
        if (mnemonic == "tris") {
            uint32_t f = evalExpr(operandAt(ops, 0, mnemonic, 1));
            if (f < 5 || f > 7) fail("'tris': port " + shown(f) + " must be 5, 6 or 7 (PORTA-PORTC)");
            emitWord(static_cast<uint16_t>(0x0060 | f));
            return;
        }

        if (mnemonic == "goto" || mnemonic == "call") {
            uint16_t k = controlAddr(operandAt(ops, 0, mnemonic, 1), mnemonic);
            emitWord(static_cast<uint16_t>((mnemonic == "goto" ? 0x2800 : 0x2000) | k));
            return;
        }

        // Instructions of the enhanced mid-range (PIC12F1xxx/PIC16F1xxx) and PIC18 cores, which
        // this 35-instruction mid-range core doesn't have.
        static const std::unordered_set<std::string> laterCores = {
            "addwfc", "subwfb", "lslf",  "lsrf",   "asrf",   "moviw", "movwi",  "addfsr", "movlb",  "movlp",
            "brw",    "callw",  "bra",   "reset",  "movff",  "lfsr",  "rcall",  "mullw",  "mulwf",  "tblrd",
            "tblwt",  "setf",   "negf",  "cpfseq", "cpfsgt", "cpfslt", "tstfsz", "dcfsnz", "infsnz", "rlncf",
            "rrncf",  "rlcf",   "rrcf",  "btg",    "daw",    "push",  "pop",    "bz",     "bnz",    "bc",
            "bnc",    "bn",     "bnn",   "bov",    "bnov",
        };
        if (laterCores.count(mnemonic)) {
            fail("'" + mnemonic + "' belongs to the enhanced mid-range/PIC18 instruction set, not this 35-instruction "
                 "mid-range core");
        }
        fail("unsupported instruction '" + mnemonic + "'");
    }

    std::vector<uint16_t> words_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::unordered_set<std::string> equateNames_;
    std::unordered_set<std::string> dataLabelNames_;
    uint32_t codeOffset_ = 0;
    uint32_t ramOffset_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Standard Intel HEX, the Microchip-programmer load format: each PIC16
// instruction word is two little-endian bytes at byte address
// `wordIndex*2`, packed 8 words (16 bytes) per data record.
std::string toIntelHex(const std::vector<uint16_t> &words) {
    std::ostringstream out;
    auto writeRecord = [&](uint16_t addr, uint8_t type, const std::vector<uint8_t> &data) {
        uint8_t sum = static_cast<uint8_t>(data.size()) + static_cast<uint8_t>(addr >> 8) +
                      static_cast<uint8_t>(addr & 0xFF) + type;
        for (uint8_t b : data) sum += b;
        uint8_t checksum = static_cast<uint8_t>((~sum) + 1);
        char buf[12];
        std::snprintf(buf, sizeof(buf), ":%02X%04X%02X", static_cast<unsigned>(data.size()), addr, type);
        out << buf;
        for (uint8_t b : data) {
            std::snprintf(buf, sizeof(buf), "%02X", b);
            out << buf;
        }
        std::snprintf(buf, sizeof(buf), "%02X", checksum);
        out << buf << "\n";
    };

    constexpr size_t kWordsPerRecord = 8;
    for (size_t i = 0; i < words.size(); i += kWordsPerRecord) {
        std::vector<uint8_t> data;
        for (size_t j = i; j < words.size() && j < i + kWordsPerRecord; j++) {
            data.push_back(static_cast<uint8_t>(words[j] & 0xFF));
            data.push_back(static_cast<uint8_t>((words[j] >> 8) & 0xFF));
        }
        writeRecord(static_cast<uint16_t>(i * 2), 0x00, data);
    }
    writeRecord(0, 0x01, {});
    return out.str();
}

// Builds the format-neutral ObjectFile a completed object-mode Assembler
// produced. A label in `a.equateNames()` is skipped (a plain compile-time
// constant, never looked up via GenericLinker's symbol table); one in
// `a.dataLabelNames()` is a data-space symbol with a byte-offset value;
// everything else is a code-space symbol needing word-to-byte scaling
// (`a.labels()` stores a word index, ObjSymbol::value is a byte offset).
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kPIC16CoffMachine;
    obj.textBytes = a.bytes();
    obj.dataSize = a.dataSize();

    for (const auto &kv : a.labels()) {
        if (a.equateNames().count(kv.first)) continue;
        bool isData = a.dataLabelNames().count(kv.first) != 0;
        uint32_t value = isData ? kv.second : kv.second * 2;
        obj.symbols.push_back({kv.first, value, /*isDefined=*/true, isData});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            // An as-yet-unseen referenced name (including the reserved
            // pseudo-symbols ".."/"..d"), classified code or data by
            // which relocation kind references it.
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false, r.kind == kPIC16RelocData});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (see Pdp10Assembler.cpp's own
// writeDebugMap(), which this mirrors). `symbols` is the exact
// (label, isFunc) list the codegen's own debugSymbols_ collects, not a
// prefix guess over every label this assembler ever sees. `<addr>` is a
// decimal word address, same as every label() value here.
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

void checkProgramSize(size_t words) {
    if (words > kPIC16ProgramWords) {
        fail("program memory exhausted: the program needs " + std::to_string(words) +
             " words, and the PIC16F84A has " + std::to_string(kPIC16ProgramWords));
    }
}

std::string assemblePIC16(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    return toIntelHex(assembler.words());
}

std::string assemblePIC16DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assemblePIC16Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
