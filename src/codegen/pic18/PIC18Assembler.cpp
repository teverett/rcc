#include "PIC18Assembler.h"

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

// `msg` without the "PIC18Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("PIC18Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// A value as written in the source: a negative expression is shown signed rather than as its
// 32-bit wrapped form.
std::string shown(uint32_t v) {
    auto s = static_cast<int32_t>(v);
    return s < 0 ? std::to_string(s) : std::to_string(v);
}

std::string hexStr(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%X", v);
    return buf;
}

// --- Parsing ----------------------------------------------------------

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
    int debugLine = 0;  // DebugLine
    std::vector<Syllable> rhs;
    std::string mnemonic;
    std::vector<std::vector<Syllable>> operands;
    int srcLine = 0;   // C source line inside an asm block, else 0
    std::string text;  // the statement's own text, for error messages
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
    if (ctx->LBRACKET()) {
        fail("bracketed operands aren't part of this target's dialect - a file register is named directly, and "
             "the extended instruction set's [k] indexed-literal-offset form needs XINST=1, which rcc's "
             "PIC18F2420 code never sets");
    }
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
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("'" + mnemonic + "' needs a plain address operand");
        }
        line.rhs = exprToSyllables(instr->operand(0)->expr());
        return line;
    }
    if (mnemonic == "res") {
        line.kind = Line::Res;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) fail("'res' needs a plain count operand");
        line.rhs = exprToSyllables(instr->operand(0)->expr());
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op: it emits no word and doesn't advance the
    // address; the assembler records (current address, N) into debugLines_ when it sees one.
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

// A pending fixup assemblePIC18Object() turns into a real ObjRelocation once assembly is done.
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

// Which linked address space a `labels_` entry lives in, so buildObjectFile() can build the right
// ObjSymbol kind. `Equate` is a plain compile-time constant, never linker-visible.
enum class LabelKind { Code, Data, Equate };

// How an operand's expression resolved: whether it named an undefined (external) symbol, and
// whether it named a linker-visible label of this object (code or data).
struct Resolved {
    uint32_t value = 0;
    std::string externalName;
    bool localCode = false;
    bool localData = false;
    bool relocated() const { return localCode || localData || !externalName.empty(); }
};

// Instructions of other PIC cores, which this PIC18 core doesn't have.
const std::unordered_set<std::string> &pic16Only() {
    static const std::unordered_set<std::string> s = {
        "rlf", "rrf", "clrw", "option", "tris", "lslf", "lsrf", "asrf", "moviw", "movwi", "movlp", "brw",
    };
    return s;
}

// The PIC18 extended instruction set (PIC18F2420 data sheet DS39631E, Table 24-3), enabled only
// by the XINST configuration bit.
const std::unordered_set<std::string> &extendedSet() {
    static const std::unordered_set<std::string> s = {
        "addfsr", "addulnk", "callw", "movsf", "movss", "pushl", "subfsr", "subulnk",
    };
    return s;
}

// --- Two-pass assembly ----------------------------------------------------
// Code space and data space are separate: `codeOffset_` counts program-memory words, `ramOffset_`
// data-memory bytes. `allowExternal_` switches between the whole-program dialect
// (assemblePIC18(), every label must resolve) and the separate-compilation dialect
// (assemblePIC18Object(), an unresolved symbol becomes a relocation).
class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    void run(const std::vector<Line> &lines) {
        classifyLabels(lines);
        stage_ = 1;
        pass(lines);
        // Checked before pass 2, whose range errors an oversized program would otherwise trip
        // first.
        if (!allowExternal_) checkPIC18ProgramSize(words_.size());
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint16_t> &words() const { return words_; }
    uint32_t dataSize() const { return ramOffset_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::unordered_map<std::string, LabelKind> &labelKinds() const { return labelKind_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void classifyLabels(const std::vector<Line> &lines) {
        for (const auto &line : lines) {
            if (line.kind == Line::Equate) {
                labelKind_[line.labels.back()] = LabelKind::Equate;
            } else if (line.kind == Line::Res) {
                for (const auto &lbl : line.labels) labelKind_[lbl] = LabelKind::Data;
            } else {
                for (const auto &lbl : line.labels) labelKind_[lbl] = LabelKind::Code;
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
            case Line::Org:
            case Line::OrgRam:
            case Line::Instr:
                for (const auto &lbl : line.labels) labels_[lbl] = codeOffset_;
                break;
            case Line::Res:
                for (const auto &lbl : line.labels) labels_[lbl] = ramOffset_;
                break;
            case Line::Equate:
            case Line::DebugLine:
                break;
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.labels.back()] = evalExpr(line.rhs);
                return;
            case Line::Org:
                codeOffset_ = evalExpr(line.rhs);
                if (codeOffset_ > 0xFFFFF) fail("'org' address " + shown(codeOffset_) + " is beyond the 20-bit program counter");
                return;
            case Line::OrgRam:
                ramOffset_ = evalExpr(line.rhs);
                return;
            case Line::Res:
                ramOffset_ += evalExpr(line.rhs);
                // Only meaningful in whole-program mode; in object mode each object's data is
                // re-based at link time and PIC18LinkerFactory.cpp checks the linked layout.
                if (stage_ == 2 && !allowExternal_ && ramOffset_ > kPIC18RamEnd) {
                    fail("Access Bank GPR space exhausted (this target allocates data only in the PIC18F2420's "
                         "128-byte Access RAM, 0x00-0x7F) - program needs too many globals/locals/temporaries");
                }
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({codeOffset_, line.debugLine});
                return;
        }
    }

    Resolved resolve(const std::vector<Syllable> &syls) {
        Resolved r;
        r.value = evalInto(syls, r);
        return r;
    }

    uint32_t evalExpr(const std::vector<Syllable> &syls) {
        Resolved r;
        return evalInto(syls, r);
    }

    uint32_t evalInto(const std::vector<Syllable> &syls, Resolved &r) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            uint32_t v = resolveSyllable(syl, r);
            total = syl.sign == '-' ? total - v : total + v;
        }
        return total;
    }

    uint32_t resolveSyllable(const Syllable &syl, Resolved &r) {
        if (syl.kind == SylKind::Group) return evalInto(syl.group, r);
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
            auto kind = labelKind_.find(syl.text);
            if (allowExternal_ && kind != labelKind_.end()) {
                if (kind->second == LabelKind::Code) r.localCode = true;
                if (kind->second == LabelKind::Data) r.localData = true;
            }
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_) {
                r.externalName = syl.text;
                return 0;
            }
            fail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    // Each word lands at `codeOffset_`, so `org` moves where code goes; a gap it skips is filled
    // with 0xFFFF, the erased program-memory value (itself a NOP).
    void emitWord(uint16_t w) {
        if (codeOffset_ < words_.size()) {
            fail("'org' moved the code address back over already-assembled code (word " +
                 std::to_string(codeOffset_) + ")");
        }
        words_.resize(codeOffset_, 0xFFFF);
        words_.push_back(w);
        codeOffset_ += 1;
    }

    void needCount(const std::vector<std::vector<Syllable>> &ops, const std::string &mnemonic, size_t lo, size_t hi) {
        if (ops.size() >= lo && ops.size() <= hi) return;
        if (lo == hi) fail("'" + mnemonic + "' needs exactly " + std::to_string(lo) + " operand(s)");
        fail("'" + mnemonic + "' needs " + std::to_string(lo) + " to " + std::to_string(hi) + " operands");
    }

    // A one-bit operand written as 0/1, or by one of its two names (`w`/`f` for the
    // destination, `access`/`banked` for the RAM-access bit, `fast` for the shadow-register
    // select).
    uint8_t flagBit(const std::vector<Syllable> &operand, const std::string &mnemonic, const char *zeroName,
                    const char *oneName, const char *what) {
        auto name = asBareIdent(operand);
        if (name && *name == zeroName) return 0;
        if (name && *name == oneName) return 1;
        if (operand.size() == 1 && operand[0].kind == SylKind::Number && operand[0].sign == 0) {
            uint32_t v = evalExpr(operand);
            if (v <= 1) return static_cast<uint8_t>(v);
        }
        fail("'" + mnemonic + "': " + what + " must be '" + zeroName + "' or '" + oneName + "' (or 0 or 1)");
    }

    uint8_t destBit(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        return flagBit(operand, mnemonic, "w", "f", "destination");
    }

    uint8_t fastBit(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        auto name = asBareIdent(operand);
        if (name && *name == "fast") return 1;
        if (operand.size() == 1 && operand[0].kind == SylKind::Number && operand[0].sign == 0) {
            uint32_t v = evalExpr(operand);
            if (v <= 1) return static_cast<uint8_t>(v);
        }
        fail("'" + mnemonic + "': the shadow-register select must be 0, 1 or 'fast'");
    }

    // Pushes a kPIC18RelocDataAbs8 relocation for a data operand at word `wordDelta` of this
    // instruction: against "..d" for one of this object's own data labels, or against the
    // external name.
    void dataReloc(const Resolved &r, const std::string &mnemonic, uint32_t wordDelta = 0) {
        if (stage_ != 2 || !allowExternal_) return;
        if (r.localCode) fail("'" + mnemonic + "': a code label isn't a data-memory address");
        uint32_t site = (codeOffset_ + wordDelta) * 2;
        if (r.localData) relocations_.push_back({site, "..d", kPIC18RelocDataAbs8});
        if (!r.externalName.empty()) relocations_.push_back({site, r.externalName, kPIC18RelocDataAbs8});
    }

    // A file-register operand `f` plus its optional RAM-access operand, as the 8-bit `f` field and
    // the `a` bit. An address up to 0xFF is an Access Bank offset (a defaults to 0: 0x00-0x7F is
    // Access RAM, 0x80-0xFF aliases the SFRs at 0xF80-0xFFF); a full 12-bit SFR address
    // 0xF80-0xFFF also defaults to the Access Bank; any other 12-bit address is reached through
    // BSR (a defaults to 1, and a = 0 is an error). A relocated data label is always an Access RAM
    // address.
    std::pair<uint8_t, uint8_t> fileOperand(const std::vector<std::vector<Syllable>> &ops, size_t fIdx,
                                            const std::string &mnemonic) {
        Resolved r = resolve(ops[fIdx]);
        dataReloc(r, mnemonic);
        std::optional<uint8_t> a;
        if (ops.size() > fIdx + 1) a = flagBit(ops[fIdx + 1], mnemonic, "access", "banked", "RAM-access operand");
        uint32_t v = r.value;
        if (r.relocated() || stage_ != 2) return {static_cast<uint8_t>(v & 0xFF), a.value_or(0)};
        if (v > 0xFFF) {
            fail("'" + mnemonic + "': file register address " + shown(v) + " is outside the 12-bit data space (0-0xFFF)");
        }
        bool access = v <= 0xFF || v >= 0xF80;
        if (!access && a && *a == 0) {
            fail("'" + mnemonic + "': file register address " + hexStr(v) +
                 " isn't in the Access Bank (0x000-0x07F, 0xF80-0xFFF), so it needs a = 1 (banked)");
        }
        return {static_cast<uint8_t>(v & 0xFF), a.value_or(access ? 0 : 1)};
    }

    // MOVFF's 12-bit source/destination: any byte of the 4096-byte data space, never Access-Bank
    // truncated (STATUS is 0xFD8 here, not 0xD8).
    uint16_t fileAddr12(const std::vector<Syllable> &operand, const std::string &mnemonic, uint32_t wordDelta) {
        Resolved r = resolve(operand);
        dataReloc(r, mnemonic, wordDelta);
        if (stage_ == 2 && !r.relocated() && r.value > 0xFFF) {
            fail("'" + mnemonic + "': address " + shown(r.value) + " is outside the 12-bit data space (0-0xFFF)");
        }
        return static_cast<uint16_t>(r.value & 0xFFF);
    }

    uint8_t bitNum(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        uint32_t v = evalExpr(operand);
        if (v > 7) fail("'" + mnemonic + "': bit number " + shown(v) + " must be 0-7");
        return static_cast<uint8_t>(v);
    }

    // An 8-bit literal: a constant from -128 to 255 (a negative one is its two's-complement byte),
    // or a data label's address, relocated like a file-register operand.
    uint8_t literal8(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        Resolved r = resolve(operand);
        dataReloc(r, mnemonic);
        auto sv = static_cast<int32_t>(r.value);
        bool fits = r.value <= 0xFF || (sv < 0 && sv >= -128);
        if (stage_ == 2 && !r.relocated() && !fits) {
            fail("'" + mnemonic + "': literal " + shown(r.value) + " doesn't fit in a byte (-128 to 255)");
        }
        return static_cast<uint8_t>(r.value & 0xFF);
    }

    uint32_t unsignedField(const std::vector<Syllable> &operand, const std::string &mnemonic, uint32_t max,
                           const std::string &what) {
        uint32_t v = evalExpr(operand);
        if (stage_ == 2 && v > max) {
            fail("'" + mnemonic + "': " + what + " " + shown(v) + " must be 0-" + std::to_string(max));
        }
        return v;
    }

    // GOTO/CALL's 20-bit absolute word address. In object mode a label of this object is
    // relocated against "..", an undefined one against its name, via the three
    // kPIC18RelocGotoCall* kinds, pushed high-nibble first, then mid, then low (the order the
    // linker's carry chain across all three patch sites needs).
    uint32_t controlAddr20(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        Resolved r = resolve(operand);
        if (stage_ == 2 && !r.relocated() && r.value > 0xFFFFF) {
            fail("'" + mnemonic + "': address " + shown(r.value) + " is beyond the 20-bit GOTO/CALL range (0-0xFFFFF words)");
        }
        if (stage_ == 2 && allowExternal_ && r.relocated()) {
            if (r.localData) fail("'" + mnemonic + "': a data label isn't a program-memory address");
            uint32_t site = codeOffset_ * 2;
            const std::string &sym = r.localCode ? std::string("..") : r.externalName;
            relocations_.push_back({site + 3, sym, kPIC18RelocGotoCallHiNibble});
            relocations_.push_back({site + 2, sym, kPIC18RelocGotoCallMid});
            relocations_.push_back({site, sym, kPIC18RelocGotoCallLo});
        }
        return r.value & 0xFFFFF;
    }

    // A relative branch's signed word offset from the next instruction, `bits` wide.
    uint16_t branchOffset(const std::vector<Syllable> &operand, const std::string &mnemonic, int bits) {
        Resolved r = resolve(operand);
        if (stage_ != 2) return 0;
        if (!r.externalName.empty()) {
            fail("'" + mnemonic + "': a relative branch can't reach the external symbol '" + r.externalName +
                 "' (use goto/call)");
        }
        if (r.localData) fail("'" + mnemonic + "': a data label isn't a program-memory address");
        int64_t delta = static_cast<int64_t>(static_cast<int32_t>(r.value)) - static_cast<int64_t>(codeOffset_) - 1;
        int64_t lo = -(int64_t{1} << (bits - 1)), hi = (int64_t{1} << (bits - 1)) - 1;
        if (delta < lo || delta > hi) {
            fail("'" + mnemonic + "': target is " + std::to_string(delta) + " words from the next instruction, outside the " +
                 std::to_string(bits) + "-bit branch range (" + std::to_string(lo) + " to " + std::to_string(hi) + ")");
        }
        return static_cast<uint16_t>(delta & ((1 << bits) - 1));
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<std::vector<Syllable>> &ops) {
        static const std::unordered_map<std::string, uint16_t> implied = {
            {"nop", 0x0000},  {"sleep", 0x0003}, {"clrwdt", 0x0004}, {"push", 0x0005}, {"pop", 0x0006},
            {"daw", 0x0007},  {"reset", 0x00FF},
            {"tblrd*", 0x0008}, {"tblrd*+", 0x0009}, {"tblrd*-", 0x000A}, {"tblrd+*", 0x000B},
            {"tblwt*", 0x000C}, {"tblwt*+", 0x000D}, {"tblwt*-", 0x000E}, {"tblwt+*", 0x000F},
        };
        if (auto it = implied.find(mnemonic); it != implied.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emitWord(it->second);
            return;
        }
        if (mnemonic == "tblrd" || mnemonic == "tblwt") {
            fail("'" + mnemonic + "' needs its table-pointer mode written onto the mnemonic: " + mnemonic + "*, " +
                 mnemonic + "*+, " + mnemonic + "*- or " + mnemonic + "+*");
        }

        static const std::unordered_map<std::string, uint16_t> fdOps = {
            {"addwfc", 0x2000}, {"addwf", 0x2400},  {"andwf", 0x1400}, {"comf", 0x1C00},   {"decf", 0x0400},
            {"decfsz", 0x2C00}, {"dcfsnz", 0x4C00}, {"incf", 0x2800},  {"incfsz", 0x3C00}, {"infsnz", 0x4800},
            {"iorwf", 0x1000},  {"movf", 0x5000},   {"rlcf", 0x3400},  {"rlncf", 0x4400},  {"rrcf", 0x3000},
            {"rrncf", 0x4000},  {"subfwb", 0x5400}, {"subwf", 0x5C00}, {"subwfb", 0x5800}, {"swapf", 0x3800},
            {"xorwf", 0x1800},
        };
        if (auto it = fdOps.find(mnemonic); it != fdOps.end()) {
            needCount(ops, mnemonic, 2, 3);
            uint8_t d = destBit(ops[1], mnemonic);
            std::vector<std::vector<Syllable>> fa = {ops[0]};
            if (ops.size() == 3) fa.push_back(ops[2]);
            auto [f, a] = fileOperand(fa, 0, mnemonic);
            emitWord(static_cast<uint16_t>(it->second | (d << 9) | (a << 8) | f));
            return;
        }

        static const std::unordered_map<std::string, uint16_t> faOps = {
            {"clrf", 0x6A00},   {"cpfseq", 0x6200}, {"cpfsgt", 0x6400}, {"cpfslt", 0x6000}, {"movwf", 0x6E00},
            {"mulwf", 0x0200},  {"negf", 0x6C00},   {"setf", 0x6800},   {"tstfsz", 0x6600},
        };
        if (auto it = faOps.find(mnemonic); it != faOps.end()) {
            needCount(ops, mnemonic, 1, 2);
            auto [f, a] = fileOperand(ops, 0, mnemonic);
            emitWord(static_cast<uint16_t>(it->second | (a << 8) | f));
            return;
        }

        static const std::unordered_map<std::string, uint16_t> fbOps = {
            {"bsf", 0x8000}, {"bcf", 0x9000}, {"btfss", 0xA000}, {"btfsc", 0xB000}, {"btg", 0x7000},
        };
        if (auto it = fbOps.find(mnemonic); it != fbOps.end()) {
            needCount(ops, mnemonic, 2, 3);
            uint8_t b = bitNum(ops[1], mnemonic);
            std::vector<std::vector<Syllable>> fa = {ops[0]};
            if (ops.size() == 3) fa.push_back(ops[2]);
            auto [f, a] = fileOperand(fa, 0, mnemonic);
            emitWord(static_cast<uint16_t>(it->second | (b << 9) | (a << 8) | f));
            return;
        }

        static const std::unordered_map<std::string, uint16_t> litOps = {
            {"sublw", 0x0800}, {"iorlw", 0x0900}, {"xorlw", 0x0A00}, {"andlw", 0x0B00},
            {"retlw", 0x0C00}, {"mullw", 0x0D00}, {"movlw", 0x0E00}, {"addlw", 0x0F00},
        };
        if (auto it = litOps.find(mnemonic); it != litOps.end()) {
            needCount(ops, mnemonic, 1, 1);
            emitWord(static_cast<uint16_t>(it->second | literal8(ops[0], mnemonic)));
            return;
        }

        static const std::unordered_map<std::string, uint16_t> branch8 = {
            {"bz", 0xE000}, {"bnz", 0xE100}, {"bc", 0xE200},  {"bnc", 0xE300},
            {"bov", 0xE400}, {"bnov", 0xE500}, {"bn", 0xE600}, {"bnn", 0xE700},
        };
        if (auto it = branch8.find(mnemonic); it != branch8.end()) {
            needCount(ops, mnemonic, 1, 1);
            emitWord(static_cast<uint16_t>(it->second | branchOffset(ops[0], mnemonic, 8)));
            return;
        }
        if (mnemonic == "bra" || mnemonic == "rcall") {
            needCount(ops, mnemonic, 1, 1);
            uint16_t n = branchOffset(ops[0], mnemonic, 11);
            emitWord(static_cast<uint16_t>((mnemonic == "bra" ? 0xD000 : 0xD800) | n));
            return;
        }

        if (mnemonic == "return" || mnemonic == "retfie") {
            needCount(ops, mnemonic, 0, 1);
            uint8_t s = ops.empty() ? 0 : fastBit(ops[0], mnemonic);
            emitWord(static_cast<uint16_t>((mnemonic == "return" ? 0x0012 : 0x0010) | s));
            return;
        }

        if (mnemonic == "goto" || mnemonic == "call") {
            needCount(ops, mnemonic, 1, mnemonic == "call" ? 2 : 1);
            uint32_t k = controlAddr20(ops[0], mnemonic);
            uint8_t s = ops.size() == 2 ? fastBit(ops[1], mnemonic) : 0;
            uint16_t first = mnemonic == "goto" ? 0xEF00 : static_cast<uint16_t>(0xEC00 | (s << 8));
            emitWord(static_cast<uint16_t>(first | (k & 0xFF)));
            emitWord(static_cast<uint16_t>(0xF000 | ((k >> 8) & 0xFFF)));
            return;
        }

        if (mnemonic == "movlb") {
            needCount(ops, mnemonic, 1, 1);
            emitWord(static_cast<uint16_t>(0x0100 | unsignedField(ops[0], mnemonic, 15, "bank")));
            return;
        }

        if (mnemonic == "lfsr") {
            needCount(ops, mnemonic, 2, 2);
            uint32_t f = unsignedField(ops[0], mnemonic, 2, "FSR number");
            Resolved k = resolve(ops[1]);
            dataReloc(k, mnemonic, /*wordDelta=*/1);
            if (stage_ == 2 && !k.relocated() && k.value > 0xFFF) {
                fail("'lfsr': literal " + shown(k.value) + " doesn't fit the 12-bit FSR (0-0xFFF)");
            }
            emitWord(static_cast<uint16_t>(0xEE00 | (f << 4) | ((k.value >> 8) & 0xF)));
            emitWord(static_cast<uint16_t>(0xF000 | (k.value & 0xFF)));
            return;
        }

        if (mnemonic == "movff") {
            needCount(ops, mnemonic, 2, 2);
            uint16_t fs = fileAddr12(ops[0], mnemonic, 0);
            uint16_t fd = fileAddr12(ops[1], mnemonic, 1);
            // DS39500A section 31, MOVFF: PCL, TOSU, TOSH and TOSL can't be the destination.
            if (stage_ == 2 && (fd == 0xFF9 || fd >= 0xFFD)) {
                fail("'movff': " + hexStr(fd) + " (PCL/TOSU/TOSH/TOSL) can't be MOVFF's destination");
            }
            emitWord(static_cast<uint16_t>(0xC000 | fs));
            emitWord(static_cast<uint16_t>(0xF000 | fd));
            return;
        }

        // MOVLW with the low/next 8 bits of a code label's byte address (`labels_` holds the word
        // address, doubled here): how the codegen gets a function's or return point's address into
        // a 16-bit value. In object mode the field is left 0 and patched with the label's own
        // linked address, whether it's defined here or in another object.
        if (mnemonic == "movlwcl" || mnemonic == "movlwch") {
            needCount(ops, mnemonic, 1, 1);
            Resolved r = resolve(ops[0]);
            uint32_t byteAddr = r.value * 2;
            uint16_t kind = mnemonic == "movlwcl" ? kPIC18RelocCodeLo : kPIC18RelocCodeHi;
            if (stage_ == 2 && allowExternal_ && r.relocated()) {
                auto name = asBareIdent(ops[0]);
                if (r.localData || !name) {
                    fail("'" + mnemonic + "' needs a bare code label under separate compilation");
                }
                relocations_.push_back({codeOffset_ * 2, ops[0][0].text, kind});
                byteAddr = 0;
            }
            uint8_t k = mnemonic == "movlwcl" ? static_cast<uint8_t>(byteAddr & 0xFF)
                                               : static_cast<uint8_t>((byteAddr >> 8) & 0xFF);
            emitWord(static_cast<uint16_t>(0x0E00 | k));
            return;
        }

        if (extendedSet().count(mnemonic)) {
            fail("'" + mnemonic + "' belongs to the PIC18 extended instruction set, which needs the XINST "
                 "configuration bit; rcc's PIC18F2420 code runs with XINST = 0 (legacy mode)");
        }
        if (pic16Only().count(mnemonic)) {
            fail("'" + mnemonic + "' belongs to the PIC16 (mid-range/enhanced mid-range) instruction set, not PIC18");
        }
        fail("unsupported instruction '" + mnemonic + "'");
    }

    std::vector<uint16_t> words_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_map<std::string, LabelKind> labelKind_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t codeOffset_ = 0;
    uint32_t ramOffset_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

std::vector<uint8_t> packWordsToBytes(const std::vector<uint16_t> &words) {
    std::vector<uint8_t> out;
    out.reserve(words.size() * 2);
    for (uint16_t w : words) {
        out.push_back(static_cast<uint8_t>(w & 0xFF));
        out.push_back(static_cast<uint8_t>((w >> 8) & 0xFF));
    }
    return out;
}

// The ObjectFile of a completed object-mode Assembler: code labels become byte-offset code
// symbols, `res` labels data symbols, and every relocation's symbol is listed (undefined when
// this object doesn't define it).
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kPIC18CoffMachine;
    obj.textBytes = packWordsToBytes(a.words());
    obj.dataSize = a.dataSize();

    for (const auto &kv : a.labelKinds()) {
        const std::string &name = kv.first;
        if (kv.second == LabelKind::Equate) continue;
        auto it = a.labels().find(name);
        if (it == a.labels().end()) continue;
        if (kv.second == LabelKind::Code) {
            obj.symbols.push_back({name, it->second * 2, /*isDefined=*/true, /*isData=*/false});
        } else {
            obj.symbols.push_back({name, it->second, /*isDefined=*/true, /*isData=*/true});
        }
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false, /*isData=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.kind});
    }
    return obj;
}

// Standard Intel HEX: each program-memory word is two little-endian bytes at byte address
// `wordIndex*2`.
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

// Plain-text FILE/SYM/LINE debug map (docs/debug-map.md). `symbols` is the exact (label, isFunc)
// list the codegen's debugSymbols_ collects; `<addr>` is the label's word address.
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

void checkPIC18ProgramSize(size_t words) {
    if (words > kPIC18ProgramWords) {
        fail("program memory exhausted: the program needs " + std::to_string(words) +
             " words, and the PIC18F2420 has " + std::to_string(kPIC18ProgramWords) + " (16 KB)");
    }
}

std::string assemblePIC18(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    return toIntelHex(assembler.words());
}

ObjectFile assemblePIC18Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

std::string assemblePIC18DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
