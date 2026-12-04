#include "Esp8266Assembler.h"

#include <algorithm>
#include <array>
#include <cstdint>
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

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("Esp8266Assembler: " + msg); }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 (same infrastructure as
// Riscv32Assembler.cpp/MipsAssembler.cpp - see those for the grammar itself) ------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// A bare register name is Reg, a bare signed number is Imm, anything else (a label or
// `label+N`) is Mem, resolved as an address.
struct Operand {
    enum Kind { Reg, Imm, Mem } kind = Imm;
    int reg = -1;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, RamOrg, Ram, Db, Dh, Dw, Instr, DebugLine, Align } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;
    std::string mnemonic;
    std::vector<Operand> operands;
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

// a0-a15 by bare number, plus this dialect's own role aliases matching Esp8266Codegen.h's
// register convention (Xtensa itself has no hardwired names beyond a0-a15 - "sp"/"ra" etc are
// a software ABI convention, same status as RISC-V's own ABI names in Riscv32Assembler.cpp).
int regNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = {
        {"a0", 0},  {"a1", 1},  {"a2", 2},   {"a3", 3},  {"a4", 4},   {"a5", 5},  {"a6", 6},  {"a7", 7},
        {"a8", 8},  {"a9", 9},  {"a10", 10}, {"a11", 11}, {"a12", 12}, {"a13", 13}, {"a14", 14}, {"a15", 15},
        {"ra", 0},  {"sp", 1},  {"t0", 2},   {"t1", 3},  {"t2", 4},   {"fp", 5},  {"s1", 6},
        {"t3", 7},  {"t4", 8},  {"t5", 9},   {"t6", 10},
    };
    auto it = names.find(lower);
    return it == names.end() ? -1 : it->second;
}

// Confirmed special-register numbers for the lx106 config (docs/platforms.md has the full
// sourcing); any other number is still accepted as a bare integer immediate.
int specialRegNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = {
        {"sar", 3},      {"litbase", 5},   {"epc1", 177},     {"epc2", 178},     {"epc3", 179},
        {"depc", 192},   {"eps2", 194},    {"eps3", 195},     {"excsave1", 209}, {"excsave2", 210},
        {"excsave3", 211}, {"interrupt", 226}, {"intset", 226}, {"intclear", 227}, {"intenable", 228},
        {"ps", 230},     {"vecbase", 231}, {"exccause", 232}, {"ccount", 234},   {"prid", 235},
        {"excvaddr", 238}, {"ccompare0", 240},
    };
    auto it = names.find(lower);
    return it == names.end() ? -1 : it->second;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) {
        fail(
            "bracketed memory operands aren't part of this target's dialect - a load/store's "
            "base register and displacement are two plain, comma-separated operands instead "
            "(see Esp8266Codegen.h)");
    }
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        if (int r = regNumber(toLower(syls[0].text)); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
    }
    bool allNumbers = true;
    for (const auto &s : syls) {
        if (s.kind != SylKind::Number) {
            allNumbers = false;
            break;
        }
    }
    op.kind = allNumbers ? Operand::Imm : Operand::Mem;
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
    if (mnemonic == "org" || mnemonic == "ramorg") {
        line.kind = mnemonic == "org" ? Line::Org : Line::RamOrg;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'" + mnemonic + "' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "align") {
        line.kind = Line::Align;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'align' needs a plain size operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "ram") {
        line.kind = Line::Ram;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'ram' needs a plain size operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db" || mnemonic == "dh") {
        line.kind = mnemonic == "dw" ? Line::Dw : mnemonic == "dh" ? Line::Dh : Line::Db;
        for (auto *op : instr->operand()) {
            if (op->LBRACKET()) fail("'" + mnemonic + "' operand can't be bracketed");
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
        return line;
    }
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

struct Relocation {
    uint32_t offset;
    std::string symbolName;
    uint16_t kind;
};

// b4const/b4constu - the only 16 literal values BEQI/BNEI/BLTI/BGEI (signed) and
// BLTUI/BGEUI (unsigned) can test against; see docs/platforms.md for sourcing.
constexpr std::array<int32_t, 16> kB4Const = {-1, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256};
constexpr std::array<uint32_t, 16> kB4ConstU = {32768, 65536, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256};

int b4ConstIndex(int32_t v) {
    for (size_t i = 0; i < kB4Const.size(); i++) {
        if (kB4Const[i] == v) return static_cast<int>(i);
    }
    return -1;
}
int b4ConstUIndex(uint32_t v) {
    for (size_t i = 0; i < kB4ConstU.size(); i++) {
        if (kB4ConstU[i] == v) return static_cast<int>(i);
    }
    return -1;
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
    uint32_t ramBase() const { return ramBase_; }
    const std::unordered_map<std::string, std::pair<uint32_t, bool>> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        ramOffset_ = 0;
        ramBase_ = 0;
        inRam_ = false;
        for (const auto &line : lines) processLine(line);
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            labels_[lbl] = {inRam_ ? ramBase_ + ramOffset_ : orgBase_ + offset_, inRam_};
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.equateName] = {evalExpr(line.exprList.at(0)), inRam_};
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                inRam_ = false;
                return;
            case Line::RamOrg:
                ramBase_ = evalExpr(line.exprList.at(0));
                inRam_ = true;
                return;
            case Line::Ram: {
                if (!inRam_) fail("'ram' used outside 'ramorg'");
                ramOffset_ += evalExpr(line.exprList.at(0));
                return;
            }
            case Line::Align: {
                if (inRam_) fail("'align' can't be used after 'ramorg'");
                uint32_t n = evalExpr(line.exprList.at(0));
                if (n == 0 || (n & (n - 1)) != 0) fail("'align' needs a power-of-two operand");
                uint32_t pad = (n - (offset_ % n)) % n;
                for (uint32_t i = 0; i < pad; i++) emitDataByte(0);
                return;
            }
            case Line::Dw: {
                if (inRam_) fail("'dw' can't be used after 'ramorg' - data lives in IRAM, RAM only reserves space");
                for (const auto &e : line.exprList) {
                    std::string externalName;
                    bool needsFlashShift = false, needsRamShift = false;
                    uint32_t v = evalExpr(e, &externalName, &needsFlashShift, &needsRamShift);
                    if (stage_ == 2 && allowExternal_) {
                        if (needsFlashShift) relocations_.push_back({offset_, "..", kEsp8266RelocAbs32Flash});
                        if (needsRamShift) relocations_.push_back({offset_, "..d", kEsp8266RelocAbs32Ram});
                        if (!externalName.empty()) {
                            bool extIsRam = externalName.rfind("g_", 0) == 0 || externalName.rfind("p_", 0) == 0;
                            relocations_.push_back(
                                {offset_, externalName, extIsRam ? kEsp8266RelocAbs32Ram : kEsp8266RelocAbs32Flash});
                        }
                    }
                    emitDataWord(v);
                }
                return;
            }
            case Line::Db:
                if (inRam_) fail("'db' can't be used after 'ramorg'");
                for (const auto &e : line.exprList) emitDataByte(static_cast<uint8_t>(evalExpr(e)));
                return;
            case Line::Dh:
                if (inRam_) fail("'dh' can't be used after 'ramorg'");
                for (const auto &e : line.exprList) emitDataHalf(static_cast<uint16_t>(evalExpr(e)));
                return;
            case Line::Instr:
                if (inRam_) fail("'" + line.mnemonic + "' can't be placed after 'ramorg'");
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsFlashShift = nullptr, bool *needsRamShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasFlash = false, wasRam = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasFlash, &wasRam);
            if (wasExternal && externalName) *externalName = syl.text;
            if (wasFlash && needsFlashShift) *needsFlashShift = true;
            if (wasRam && needsRamShift) *needsRamShift = true;
            if (syl.sign == '-') {
                total -= v;
            } else {
                total += v;
            }
        }
        return total;
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasFlash, bool *wasRam) {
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
            if (allowExternal_) {
                if (it->second.second) {
                    if (wasRam) *wasRam = true;
                } else {
                    if (wasFlash) *wasFlash = true;
                }
            }
            return it->second.first;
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

    // --- byte emission -------------------------------------------------
    void emitDataByte(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emitDataHalf(uint16_t v) {
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        offset_ += 2;
    }
    void emitDataWord(uint32_t v) {
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
        offset_ += 4;
    }
    // Every real instruction, 16- or 24-bit, little-endian (op0 - the format discriminator - in
    // the low nibble of the first byte).
    void emitInsn24(uint32_t word) {
        bytes_.push_back(static_cast<uint8_t>(word & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((word >> 8) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((word >> 16) & 0xFF));
        offset_ += 3;
    }
    void emitInsn16(uint32_t word) {
        bytes_.push_back(static_cast<uint8_t>(word & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((word >> 8) & 0xFF));
        offset_ += 2;
    }

    static uint8_t requireReg(const Operand &op, const std::string &mnemonic) {
        if (op.kind != Operand::Reg) fail("'" + mnemonic + "' needs a register operand");
        return static_cast<uint8_t>(op.reg);
    }
    static const Operand &requireOperand(const std::vector<Operand> &ops, size_t i, const std::string &mnemonic) {
        if (ops.size() <= i) fail("'" + mnemonic + "': missing operand");
        return ops[i];
    }
    uint32_t evalPlainImm(const Operand &op) {
        if (op.kind == Operand::Reg) fail("expected an immediate, not a register");
        return evalExpr(op.expr);
    }
    int32_t evalSignedImm(const Operand &op, int32_t lo, int32_t hi, const std::string &what) {
        int32_t v = static_cast<int32_t>(evalPlainImm(op));
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail(what + " out of range [" + std::to_string(lo) + "," + std::to_string(hi) + "]: " + std::to_string(v));
        }
        return v;
    }

    // Resolves a special-register operand: either a named alias or a bare 0-255 number.
    uint32_t evalSpecialReg(const Operand &op) {
        if (op.kind == Operand::Reg) fail("expected a special-register name or number, not an 'aN' register");
        if (op.kind == Operand::Mem && op.expr.size() == 1 && op.expr[0].kind == SylKind::Symbol) {
            int sr = specialRegNumber(toLower(op.expr[0].text));
            if (sr >= 0) return static_cast<uint32_t>(sr);
        }
        uint32_t v = evalPlainImm(op);
        if (stage_ == 2 && v > 255) fail("special-register number out of range [0,255]: " + std::to_string(v));
        return v;
    }

    // --- branch displacement helpers -----------------------------------
    // Every Xtensa branch's own displacement is relative to the branch instruction's PC+4 (not
    // PC+3/"the next instruction" - see docs/platforms.md for sourcing), regardless of whether
    // the branch itself is 16 or 24 bits wide.
    int32_t branchDelta(const Operand &target, const std::string &mnemonic) {
        if (target.kind != Operand::Mem) fail("'" + mnemonic + "': target must be a label");
        uint32_t targetAddr = evalExpr(target.expr);
        return static_cast<int32_t>(targetAddr) - static_cast<int32_t>(orgBase_ + offset_ + 4);
    }

    void checkRange(int32_t v, int32_t lo, int32_t hi, const std::string &what) {
        if (stage_ == 2 && (v < lo || v > hi)) fail(what + " out of range");
    }

    // --- 24-bit register-compare/bit-test branches (as,at,label) -------
    void encodeBranchReg(uint32_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
        uint8_t t = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
        int32_t delta = branchDelta(requireOperand(ops, 2, mnemonic), mnemonic);
        checkRange(delta, -128, 127, "'" + mnemonic + "' branch displacement");
        emitInsn24(base | (static_cast<uint32_t>(s) << 8) | (static_cast<uint32_t>(t) << 4) |
                   ((static_cast<uint32_t>(delta) & 0xFFu) << 16));
    }
    // BBCI/BBSI (as,bit,label).
    void encodeBranchBitImm(uint32_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
        uint32_t bit = evalPlainImm(requireOperand(ops, 1, mnemonic));
        if (stage_ == 2 && bit > 31) fail("'" + mnemonic + "' bit number out of range [0,31]");
        int32_t delta = branchDelta(requireOperand(ops, 2, mnemonic), mnemonic);
        checkRange(delta, -128, 127, "'" + mnemonic + "' branch displacement");
        emitInsn24(base | (((bit >> 4) & 1u) << 12) | (static_cast<uint32_t>(s) << 8) | ((bit & 0xFu) << 4) |
                   ((static_cast<uint32_t>(delta) & 0xFFu) << 16));
    }
    // BEQZ/BNEZ/BLTZ/BGEZ (as,label).
    void encodeBranchZero(uint32_t base, const std::vector<Operand> &ops, const std::string &mnemonic) {
        uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
        int32_t delta = branchDelta(requireOperand(ops, 1, mnemonic), mnemonic);
        checkRange(delta, -2048, 2047, "'" + mnemonic + "' branch displacement");
        emitInsn24(base | (static_cast<uint32_t>(s) << 8) | ((static_cast<uint32_t>(delta) & 0xFFFu) << 12));
    }
    // BEQI/BNEI/BLTI/BGEI/BLTUI/BGEUI (as,const,label).
    void encodeBranchImm(uint32_t base, bool isUnsigned, const std::vector<Operand> &ops, const std::string &mnemonic) {
        uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
        int32_t rawImm = static_cast<int32_t>(evalPlainImm(requireOperand(ops, 1, mnemonic)));
        int idx = isUnsigned ? b4ConstUIndex(static_cast<uint32_t>(rawImm)) : b4ConstIndex(rawImm);
        if (idx < 0) {
            fail("'" + mnemonic + "': " + std::to_string(rawImm) +
                 " isn't one of this instruction's 16 representable constants");
        }
        int32_t delta = branchDelta(requireOperand(ops, 2, mnemonic), mnemonic);
        checkRange(delta, -128, 127, "'" + mnemonic + "' branch displacement");
        emitInsn24(base | (static_cast<uint32_t>(s) << 8) | (static_cast<uint32_t>(idx) << 12) |
                   ((static_cast<uint32_t>(delta) & 0xFFu) << 16));
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        // --- 3-register ALU (ar,as,at) --------------------------------
        static const std::unordered_map<std::string, uint32_t> reg3 = {
            {"add", 0x800000},   {"addx2", 0x900000}, {"addx4", 0xa00000}, {"addx8", 0xb00000},
            {"sub", 0xc00000},   {"subx2", 0xd00000}, {"subx4", 0xe00000}, {"subx8", 0xf00000},
            {"and", 0x100000},   {"or", 0x200000},    {"xor", 0x300000},   {"src", 0x810000},
            {"moveqz", 0x830000}, {"movnez", 0x930000}, {"movltz", 0xa30000}, {"movgez", 0xb30000},
            {"mull", 0x820000},  {"mul16u", 0xc10000}, {"mul16s", 0xd10000},
        };
        if (auto it = reg3.find(mnemonic); it != reg3.end()) {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 2, mnemonic), mnemonic);
            emitInsn24(it->second | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(s) << 8) |
                       (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "mov") {  // pseudo: or rd,rs,rs
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            emitInsn24(0x200000u | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(s) << 8) |
                       (static_cast<uint32_t>(s) << 4));
            return;
        }
        // --- 2-register "ar,at" forms (dest in r, src in t) ------------
        static const std::unordered_map<std::string, uint32_t> reg2RT = {
            {"neg", 0x600000}, {"abs", 0x600100}, {"srl", 0x910000}, {"sra", 0xb10000},
        };
        if (auto it = reg2RT.find(mnemonic); it != reg2RT.end()) {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            emitInsn24(it->second | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "sll") {  // "ar,as" (dest in r, src in s)
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            emitInsn24(0xa10000u | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(s) << 8));
            return;
        }
        if (mnemonic == "nsa" || mnemonic == "nsau") {  // "at,as"
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t base = mnemonic == "nsa" ? 0x40e000u : 0x40f000u;
            emitInsn24(base | (static_cast<uint32_t>(s) << 8) | (static_cast<uint32_t>(t) << 4));
            return;
        }
        // --- 1-register "as" forms --------------------------------------
        static const std::unordered_map<std::string, uint32_t> reg1S = {
            {"ssr", 0x400000}, {"ssl", 0x401000}, {"ssa8l", 0x402000}, {"ssa8b", 0x403000},
        };
        if (auto it = reg1S.find(mnemonic); it != reg1S.end()) {
            uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emitInsn24(it->second | (static_cast<uint32_t>(s) << 8));
            return;
        }
        if (mnemonic == "ssai") {
            uint32_t sa = evalPlainImm(requireOperand(ops, 0, mnemonic));
            if (stage_ == 2 && sa > 31) fail("'ssai' shift amount out of range [0,31]");
            emitInsn24(0x404000u | ((sa & 0xFu) << 8) | (((sa >> 4) & 1u) << 4));
            return;
        }
        if (mnemonic == "slli") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t sa = evalPlainImm(requireOperand(ops, 2, mnemonic));
            if (stage_ == 2 && (sa < 1 || sa > 31)) fail("'slli' shift amount out of range [1,31]");
            uint32_t sal = (32u - sa) & 0x1Fu;
            emitInsn24(0x010000u | ((sal & 0xFu) << 4) | (((sal >> 4) & 1u) << 20) | (static_cast<uint32_t>(r) << 12) |
                       (static_cast<uint32_t>(s) << 8));
            return;
        }
        if (mnemonic == "srai") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t sa = evalPlainImm(requireOperand(ops, 2, mnemonic));
            if (stage_ == 2 && sa > 31) fail("'srai' shift amount out of range [0,31]");
            emitInsn24(0x210000u | (((sa >> 4) & 1u) << 20) | (static_cast<uint32_t>(r) << 12) | ((sa & 0xFu) << 8) |
                       (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "srli") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t sa = evalPlainImm(requireOperand(ops, 2, mnemonic));
            if (stage_ == 2 && sa > 15) fail("'srli' shift amount out of range [0,15]");
            emitInsn24(0x410000u | (static_cast<uint32_t>(r) << 12) | ((sa & 0xFu) << 8) | (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "extui") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t shift = evalPlainImm(requireOperand(ops, 2, mnemonic));
            uint32_t bits = evalPlainImm(requireOperand(ops, 3, mnemonic));
            if (stage_ == 2 && shift > 31) fail("'extui' shift out of range [0,31]");
            if (stage_ == 2 && (bits < 1 || bits > 16)) fail("'extui' numbits out of range [1,16]");
            uint32_t op1 = 4u | ((shift >> 4) & 1u);
            uint32_t op2 = (bits - 1u) & 0xFu;
            emitInsn24((op2 << 20) | (op1 << 16) | (static_cast<uint32_t>(r) << 12) | ((shift & 0xFu) << 8) |
                       (static_cast<uint32_t>(t) << 4));
            return;
        }
        // --- immediate ALU (RRI8) --------------------------------------
        if (mnemonic == "addi") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            int32_t imm = evalSignedImm(requireOperand(ops, 2, mnemonic), -128, 127, "'addi' immediate");
            emitInsn24(0x00c002u | (static_cast<uint32_t>(t) << 4) | (static_cast<uint32_t>(s) << 8) |
                       ((static_cast<uint32_t>(imm) & 0xFFu) << 16));
            return;
        }
        if (mnemonic == "addmi") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            int32_t imm = evalSignedImm(requireOperand(ops, 2, mnemonic), -32768, 32512, "'addmi' immediate");
            if (stage_ == 2 && (imm % 256) != 0) fail("'addmi' immediate must be a multiple of 256");
            uint32_t imm8 = (static_cast<uint32_t>(imm) >> 8) & 0xFFu;
            emitInsn24(0x00d002u | (static_cast<uint32_t>(t) << 4) | (static_cast<uint32_t>(s) << 8) | (imm8 << 16));
            return;
        }
        if (mnemonic == "movi") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            int32_t imm = evalSignedImm(requireOperand(ops, 1, mnemonic), -2048, 2047, "'movi' immediate");
            uint32_t imm12 = static_cast<uint32_t>(imm) & 0xFFFu;
            uint32_t s = (imm12 >> 8) & 0xFu;
            uint32_t imm8 = imm12 & 0xFFu;
            emitInsn24(0x00a002u | (static_cast<uint32_t>(t) << 4) | (s << 8) | (imm8 << 16));
            return;
        }
        // --- loads/stores (at,as,offset) --------------------------------
        static const std::unordered_map<std::string, std::pair<uint32_t, int>> memOps = {
            // {base, scale(0=byte,1=half,2=word)}
            {"l8ui", {0x000002, 0}}, {"s8i", {0x004002, 0}},
            {"l16ui", {0x001002, 1}}, {"l16si", {0x009002, 1}}, {"s16i", {0x005002, 1}},
            {"l32i", {0x002002, 2}}, {"s32i", {0x006002, 2}},
        };
        if (auto it = memOps.find(mnemonic); it != memOps.end()) {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t off = ops.size() > 2 ? evalPlainImm(ops[2]) : 0;
            int scale = it->second.second;
            if (stage_ == 2 && (off & ((1u << scale) - 1u)) != 0) {
                fail("'" + mnemonic + "' displacement must be a multiple of " + std::to_string(1 << scale));
            }
            uint32_t imm8 = off >> scale;
            if (stage_ == 2 && imm8 > 255) fail("'" + mnemonic + "' displacement out of range");
            emitInsn24(it->second.first | (static_cast<uint32_t>(t) << 4) | (static_cast<uint32_t>(s) << 8) |
                       (imm8 << 16));
            return;
        }
        // --- register-compare / bit-test branches (as,at,label) ---------
        static const std::unordered_map<std::string, uint32_t> branchReg = {
            {"bnone", 0x000007}, {"beq", 0x001007}, {"blt", 0x002007}, {"bltu", 0x003007}, {"ball", 0x004007},
            {"bbc", 0x005007}, {"bany", 0x008007}, {"bne", 0x009007}, {"bge", 0x00a007}, {"bgeu", 0x00b007},
            {"bnall", 0x00c007}, {"bbs", 0x00d007},
        };
        if (auto it = branchReg.find(mnemonic); it != branchReg.end()) {
            encodeBranchReg(it->second, ops, mnemonic);
            return;
        }
        if (mnemonic == "bbci" || mnemonic == "bbsi") {
            encodeBranchBitImm(mnemonic == "bbci" ? 0x006007u : 0x00e007u, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, uint32_t> branchZero = {
            {"beqz", 0x000016}, {"bnez", 0x000056}, {"bltz", 0x000096}, {"bgez", 0x0000d6},
        };
        if (auto it = branchZero.find(mnemonic); it != branchZero.end()) {
            encodeBranchZero(it->second, ops, mnemonic);
            return;
        }
        static const std::unordered_map<std::string, std::pair<uint32_t, bool>> branchImm = {
            {"beqi", {0x000026, false}}, {"bnei", {0x000066, false}}, {"blti", {0x0000a6, false}},
            {"bgei", {0x0000e6, false}}, {"bltui", {0x0000b6, true}}, {"bgeui", {0x0000f6, true}},
        };
        if (auto it = branchImm.find(mnemonic); it != branchImm.end()) {
            encodeBranchImm(it->second.first, it->second.second, ops, mnemonic);
            return;
        }
        if (mnemonic == "j") {
            int32_t delta = branchDelta(requireOperand(ops, 0, mnemonic), mnemonic);
            checkRange(delta, -131072, 131071, "'j' displacement");
            emitInsn24(((static_cast<uint32_t>(delta) & 0x3FFFFu) << 6) | 0x6u);
            return;
        }
        if (mnemonic == "call0") {
            const Operand &target = requireOperand(ops, 0, mnemonic);
            if (target.kind != Operand::Mem) fail("'call0': target must be a label");
            std::string externalName;
            uint32_t targetAddr = evalExpr(target.expr, &externalName);
            if (stage_ == 2 && allowExternal_ && !externalName.empty()) {
                relocations_.push_back({offset_, externalName, kEsp8266RelocCall0});
                emitInsn24(0x5u);
                return;
            }
            uint32_t pcAligned = (orgBase_ + offset_) & ~3u;
            int32_t delta = (static_cast<int32_t>(targetAddr) - static_cast<int32_t>(pcAligned + 4));
            if (stage_ == 2 && (delta & 3) != 0) fail("'call0' target must be 4-byte aligned");
            int32_t word4 = delta >> 2;
            checkRange(word4, -131072, 131071, "'call0' displacement");
            emitInsn24(((static_cast<uint32_t>(word4) & 0x3FFFFu) << 6) | 0x5u);
            return;
        }
        if (mnemonic == "callx0") {
            uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emitInsn24(0x0000c0u | (static_cast<uint32_t>(s) << 8));
            return;
        }
        if (mnemonic == "jx") {
            uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            emitInsn24(0x0000a0u | (static_cast<uint32_t>(s) << 8));
            return;
        }
        if (mnemonic == "ret") {
            if (!ops.empty()) fail("'ret' takes no operand");
            emitInsn24(0x000080u);
            return;
        }
        if (mnemonic == "l32r") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            const Operand &target = requireOperand(ops, 1, mnemonic);
            if (target.kind != Operand::Mem) fail("'l32r': target must be a label");
            uint32_t targetAddr = evalExpr(target.expr);
            uint32_t pcPlus3Aligned = (orgBase_ + offset_ + 3) & ~3u;
            int32_t byteDelta = static_cast<int32_t>(targetAddr) - static_cast<int32_t>(pcPlus3Aligned);
            if (stage_ == 2 && (byteDelta & 3) != 0) fail("'l32r' literal must be 4-byte aligned");
            if (stage_ == 2 && (byteDelta < -262144 || byteDelta > -4)) {
                fail("'l32r' literal is out of its backward-only range (must be 4..262144 bytes before the instruction)");
            }
            uint32_t imm16 = (static_cast<uint32_t>(byteDelta >> 2)) & 0xFFFFu;
            emitInsn24(0x000001u | (static_cast<uint32_t>(t) << 4) | (imm16 << 8));
            return;
        }
        static const std::unordered_map<std::string, uint32_t> srOps = {
            {"rsr", 0x030000}, {"wsr", 0x130000}, {"xsr", 0x610000},
        };
        if (auto it = srOps.find(mnemonic); it != srOps.end()) {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint32_t sr = evalSpecialReg(requireOperand(ops, 1, mnemonic));
            emitInsn24(it->second | (static_cast<uint32_t>(t) << 4) | ((sr & 0xFFu) << 8));
            return;
        }
        // --- sync/system group, no operands -----------------------------
        static const std::unordered_map<std::string, uint32_t> noOperand = {
            {"isync", 0x002000}, {"rsync", 0x002010}, {"esync", 0x002020}, {"dsync", 0x002030},
            {"excw", 0x002080},  {"memw", 0x0020c0},  {"extw", 0x0020d0},  {"nop", 0x0020f0},
            {"ill", 0x000000},   {"syscall", 0x005000}, {"simcall", 0x005100}, {"rfe", 0x003000},
            {"rfde", 0x003200},
        };
        if (auto it = noOperand.find(mnemonic); it != noOperand.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emitInsn24(it->second);
            return;
        }
        if (mnemonic == "break") {
            uint32_t s = evalPlainImm(requireOperand(ops, 0, mnemonic)) & 0xFu;
            uint32_t t = evalPlainImm(requireOperand(ops, 1, mnemonic)) & 0xFu;
            emitInsn24(0x004000u | (s << 8) | (t << 4));
            return;
        }
        if (mnemonic == "rfi") {
            uint32_t level = evalPlainImm(requireOperand(ops, 0, mnemonic)) & 0xFu;
            emitInsn24(0x003010u | (level << 8));
            return;
        }
        if (mnemonic == "rsil") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint32_t level = evalPlainImm(requireOperand(ops, 1, mnemonic)) & 0xFu;
            emitInsn24(0x006000u | (level << 8) | (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "waiti") {
            uint32_t level = evalPlainImm(requireOperand(ops, 0, mnemonic)) & 0xFu;
            emitInsn24(0x007000u | (level << 8));
            return;
        }
        // --- 16-bit density instructions ---------------------------------
        if (mnemonic == "l32i.n" || mnemonic == "s32i.n") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint32_t off = ops.size() > 2 ? evalPlainImm(ops[2]) : 0;
            if (stage_ == 2 && (off & 3) != 0) fail("'" + mnemonic + "' displacement must be a multiple of 4");
            uint32_t r = (off >> 2) & 0xFu;
            if (stage_ == 2 && off > 60) fail("'" + mnemonic + "' displacement out of range [0,60]");
            uint32_t base = mnemonic == "l32i.n" ? 0x0008u : 0x0009u;
            emitInsn16(base | (static_cast<uint32_t>(t) << 4) | (static_cast<uint32_t>(s) << 8) | (r << 12));
            return;
        }
        if (mnemonic == "add.n") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            uint8_t t = requireReg(requireOperand(ops, 2, mnemonic), mnemonic);
            emitInsn16(0x000au | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(s) << 8) |
                       (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "addi.n") {
            uint8_t r = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            int32_t imm = static_cast<int32_t>(evalPlainImm(requireOperand(ops, 2, mnemonic)));
            if (stage_ == 2 && imm != -1 && (imm < 1 || imm > 15)) fail("'addi.n' immediate must be -1 or 1..15");
            uint32_t t = imm == -1 ? 0u : static_cast<uint32_t>(imm);
            emitInsn16(0x000bu | (static_cast<uint32_t>(r) << 12) | (static_cast<uint32_t>(s) << 8) | (t << 4));
            return;
        }
        if (mnemonic == "mov.n") {
            uint8_t t = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            uint8_t s = requireReg(requireOperand(ops, 1, mnemonic), mnemonic);
            emitInsn16(0x000du | (static_cast<uint32_t>(s) << 8) | (static_cast<uint32_t>(t) << 4));
            return;
        }
        if (mnemonic == "movi.n") {
            uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            int32_t imm = evalSignedImm(requireOperand(ops, 1, mnemonic), -32, 95, "'movi.n' immediate");
            uint32_t imm7 = static_cast<uint32_t>(imm) & 0x7Fu;
            uint32_t t = (imm7 >> 4) & 0x7u;
            uint32_t r = imm7 & 0xFu;
            emitInsn16(0x000cu | (static_cast<uint32_t>(s) << 8) | (r << 12) | (t << 4));
            return;
        }
        if (mnemonic == "beqz.n" || mnemonic == "bnez.n") {
            uint8_t s = requireReg(requireOperand(ops, 0, mnemonic), mnemonic);
            const Operand &target = requireOperand(ops, 1, mnemonic);
            if (target.kind != Operand::Mem) fail("'" + mnemonic + "': target must be a label");
            uint32_t targetAddr = evalExpr(target.expr);
            int32_t delta = static_cast<int32_t>(targetAddr) - static_cast<int32_t>(orgBase_ + offset_ + 4);
            if (stage_ == 2 && (delta < 0 || delta > 63)) {
                fail("'" + mnemonic + "': narrow branches only reach forward, 0..63 bytes");
            }
            uint32_t imm6 = static_cast<uint32_t>(delta) & 0x3Fu;
            uint32_t tBase = mnemonic == "beqz.n" ? 0x8u : 0xCu;
            uint32_t t = tBase | ((imm6 >> 4) & 3u);
            uint32_t r = imm6 & 0xFu;
            uint32_t base = mnemonic == "beqz.n" ? 0x008cu : 0x00ccu;
            emitInsn16((base & 0xFu) | (static_cast<uint32_t>(s) << 8) | (t << 4) | (r << 12));
            return;
        }
        static const std::unordered_map<std::string, uint32_t> narrowNoOperand = {
            {"ret.n", 0xf00d}, {"nop.n", 0xf03d}, {"ill.n", 0xf06d},
        };
        if (auto it = narrowNoOperand.find(mnemonic); it != narrowNoOperand.end()) {
            if (!ops.empty()) fail("'" + mnemonic + "' takes no operand");
            emitInsn16(it->second);
            return;
        }
        if (mnemonic == "break.n") {
            uint32_t s = evalPlainImm(requireOperand(ops, 0, mnemonic)) & 0xFu;
            emitInsn16(0xf02du | (s << 8));
            return;
        }

        fail("unsupported instruction '" + mnemonic + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, std::pair<uint32_t, bool>> labels_;  // (address, isRam)
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t ramOffset_ = 0;
    uint32_t ramBase_ = 0;
    bool inRam_ = false;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kEsp8266CoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    for (const auto &kv : a.labels()) {
        // RAM-space labels carry an absolute data-space value (isData), same convention
        // STM32Assembler.cpp/Riscv32Assembler.cpp's own object-mode symbol tables use.
        bool isRam = kv.second.second;
        uint32_t value = isRam ? kv.second.first : kv.second.first - a.orgBase();
        obj.symbols.push_back({kv.first, value, /*isDefined=*/true, /*isData=*/isRam});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            bool extIsRam = r.symbolName.rfind("g_", 0) == 0 || r.symbolName.rfind("p_", 0) == 0;
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false, /*isData=*/extIsRam});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.offset, r.symbolName, r.kind});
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
        uint32_t addr = a.labels().at(name).first;
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_"
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleEsp8266(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleEsp8266DebugMap(const std::string &asmText, const std::string &sourcePath,
                                     const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleEsp8266Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
