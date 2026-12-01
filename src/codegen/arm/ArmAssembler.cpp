#include "ArmAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <functional>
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
#include "misc/Interval.h"

namespace rcc {

namespace {

// Carries the bare message so a caller can add source-line context before rethrowing.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("ArmAssembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ----------------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

// One comma-separated operand: `[expr]` (with an optional prefix word, `wb`) or a bare expr.
struct Operand {
    bool bracketed = false;
    std::string prefix;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Dw, Db, Dh, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Dw/Db/Dh (N)
    std::string mnemonic;                           // Instr
    std::vector<Operand> operands;                  // Instr
    int srcLine = 0;                                // C source line inside an asm block, else 0
    std::string text;                               // statement text, for error messages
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

std::string sylText(const std::vector<Syllable> &syls) {
    std::string out;
    for (const auto &s : syls) {
        if (!out.empty() && s.sign == 0) out += ' ';
        if (s.sign) out += s.sign;
        out += s.kind == SylKind::Group ? "(" + sylText(s.group) + ")" : s.text;
    }
    return out;
}

std::string opText(const Operand &op) {
    std::string body = sylText(op.expr);
    if (!op.bracketed) return body;
    return (op.prefix.empty() ? "" : op.prefix + " ") + "[" + body + "]";
}

// r0-r15 plus the UAL names sb (r9), sl (r10), fp (r11), ip (r12), sp, lr, pc.
int coreReg(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = [] {
        std::unordered_map<std::string, int> m;
        for (int i = 0; i < 16; i++) m["r" + std::to_string(i)] = i;
        m["sb"] = 9;
        m["sl"] = 10;
        m["fp"] = 11;
        m["ip"] = 12;
        m["sp"] = 13;
        m["lr"] = 14;
        m["pc"] = 15;
        return m;
    }();
    auto it = names.find(lower);
    return it == names.end() ? -1 : it->second;
}

int sylReg(const Syllable &s) { return s.kind == SylKind::Symbol ? coreReg(toLower(s.text)) : -1; }

bool sylIs(const Syllable &s, const char *word) {
    return s.kind == SylKind::Symbol && s.sign == 0 && toLower(s.text) == word;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    Operand op;
    op.bracketed = ctx->LBRACKET() != nullptr;
    if (ctx->size) op.prefix = toLower(ctx->size->getText());
    op.expr = exprToSyllables(ctx->expr());
    return op;
}

int pseudoOpNumber(RccAsmParser::InstrStmtContext *instr, const std::string &mnemonic) {
    if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
        fail(mnemonic + " takes exactly one bare non-negative number");
    }
    std::vector<Syllable> syls = exprToSyllables(instr->operand(0)->expr());
    if (syls.size() != 1 || syls[0].kind != SylKind::Number || syls[0].sign != 0) {
        fail(mnemonic + " takes exactly one bare non-negative number");
    }
    return std::stoi(syls[0].text);
}

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) return line;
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
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db" || mnemonic == "dh") {
        line.kind = mnemonic == "dw" ? Line::Dw : mnemonic == "db" ? Line::Db : Line::Dh;
        for (auto *op : instr->operand()) {
            if (op->LBRACKET()) fail("'" + mnemonic + "' operand can't be bracketed");
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
        return line;
    }
    // Debug-map line marker: emits nothing, records (address, N) for the debug map.
    if (mnemonic == "__line") {
        line.kind = Line::DebugLine;
        line.debugLine = pseudoOpNumber(instr, mnemonic);
        return line;
    }

    line.kind = Line::Instr;
    line.mnemonic = mnemonic;
    for (auto *op : instr->operand()) line.operands.push_back(buildOperand(op));
    return line;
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
            std::string t = lineCtx->getText();
            while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
            fail(withSourceLine(srcLine, t, e.msg));
        }
        line.srcLine = srcLine;
        lines.push_back(std::move(line));
    }
    return lines;
}

// A pending fixup turned into an ObjRelocation once assembly is done.
// `symbolName` is the unresolved reference, or the reserved pseudo-symbol
// ".." for a same-file address's base-shift; `kind` is one of
// kArmRelocRel24/MovWLo/MovTHi.
struct Relocation {
    uint32_t offset;
    std::string symbolName;
    uint16_t kind;
};

// --- Instruction table (ARM DDI 0406C, chapter A5 encoding tables) ---------------

enum class Kind {
    DPArith, DPMove, DPTest, ShiftAlias, Rrx, Adr, MovW, MovT,
    Mul, Mla, MulLong, HalfMul4, HalfMul3, HalfMulLong, Sat3,
    MediaMul4, MediaMul3, MediaMulLong, Parallel, Pkh, Ssat, Usat, Ssat16, Usat16,
    Extend, ExtendAdd, Rev, Bfx, Bfc, Bfi,
    Mrs, Msr, Hint, Dbg, BxReg, Branch, Blx,
    LdSt, LdStT, LdStExtra, LdStExtraT, LdStDual, Pld,
    BlockTransfer, Push, Pop, Swp, Ldrex, Ldrexd, Strex, Strexd, Barrier, NoOperands,
    Svc, Imm16Split, Smc, Cps, Setend, Srs, Rfe,
    Cdp, McrMrc, McrrMrrc, LdcStc, CodegenLdSt,
};

struct Spec {
    Kind kind;
    uint32_t bits;
    bool allowS = false;
    bool uncond = false;  // fixed condition field already in `bits`; no condition suffix
};

using Table = std::unordered_map<std::string, Spec>;

const Table &instructionTable() {
    static const Table table = [] {
        Table t;
        auto c = [&t](const std::string &m, Kind k, uint32_t bits, bool s = false) { t[m] = {k, bits, s, false}; };
        auto u = [&t](const std::string &m, Kind k, uint32_t bits) { t[m] = {k, bits, false, true}; };

        // Data processing: opcode in bits 24:21.
        const std::pair<const char *, uint32_t> arith[] = {{"and", 0x0}, {"eor", 0x1}, {"sub", 0x2}, {"rsb", 0x3},
                                                           {"add", 0x4}, {"adc", 0x5}, {"sbc", 0x6}, {"rsc", 0x7},
                                                           {"orr", 0xC}, {"bic", 0xE}};
        for (const auto &[m, op] : arith) c(m, Kind::DPArith, op << 21, true);
        c("mov", Kind::DPMove, 0xDu << 21, true);
        c("mvn", Kind::DPMove, 0xFu << 21, true);
        const std::pair<const char *, uint32_t> tests[] = {{"tst", 0x8}, {"teq", 0x9}, {"cmp", 0xA}, {"cmn", 0xB}};
        for (const auto &[m, op] : tests) c(m, Kind::DPTest, (op << 21) | (1u << 20));
        c("lsl", Kind::ShiftAlias, 0, true);
        c("lsr", Kind::ShiftAlias, 1, true);
        c("asr", Kind::ShiftAlias, 2, true);
        c("ror", Kind::ShiftAlias, 3, true);
        c("rrx", Kind::Rrx, 0, true);
        c("adr", Kind::Adr, 0);
        c("movw", Kind::MovW, 0x03000000);
        c("movt", Kind::MovT, 0x03400000);

        // Multiply and multiply-accumulate.
        c("mul", Kind::Mul, 0x00000090, true);
        c("mla", Kind::Mla, 0x00200090, true);
        c("mls", Kind::Mla, 0x00600090);
        c("umaal", Kind::MulLong, 0x00400090);
        c("umull", Kind::MulLong, 0x00800090, true);
        c("umlal", Kind::MulLong, 0x00A00090, true);
        c("smull", Kind::MulLong, 0x00C00090, true);
        c("smlal", Kind::MulLong, 0x00E00090, true);
        // Halfword multiplies: N (bit 5) picks Rn's half, M (bit 6) Rm's.
        const std::pair<const char *, uint32_t> halves[] = {{"bb", 0x00}, {"tb", 0x20}, {"bt", 0x40}, {"tt", 0x60}};
        for (const auto &[xy, nm] : halves) {
            c(std::string("smla") + xy, Kind::HalfMul4, 0x01000080 | nm);
            c(std::string("smlal") + xy, Kind::HalfMulLong, 0x01400080 | nm);
            c(std::string("smul") + xy, Kind::HalfMul3, 0x01600080 | nm);
        }
        c("smlawb", Kind::HalfMul4, 0x01200080);
        c("smlawt", Kind::HalfMul4, 0x012000C0);
        c("smulwb", Kind::HalfMul3, 0x012000A0);
        c("smulwt", Kind::HalfMul3, 0x012000E0);
        c("qadd", Kind::Sat3, 0x01000050);
        c("qsub", Kind::Sat3, 0x01200050);
        c("qdadd", Kind::Sat3, 0x01400050);
        c("qdsub", Kind::Sat3, 0x01600050);

        // Media signed multiplies: cond 01110 op1 Rd Ra Rm op2 1 Rn.
        c("smlad", Kind::MediaMul4, 0x07000010);
        c("smladx", Kind::MediaMul4, 0x07000030);
        c("smlsd", Kind::MediaMul4, 0x07000050);
        c("smlsdx", Kind::MediaMul4, 0x07000070);
        c("smuad", Kind::MediaMul3, 0x0700F010);
        c("smuadx", Kind::MediaMul3, 0x0700F030);
        c("smusd", Kind::MediaMul3, 0x0700F050);
        c("smusdx", Kind::MediaMul3, 0x0700F070);
        c("sdiv", Kind::MediaMul3, 0x0710F010);
        c("udiv", Kind::MediaMul3, 0x0730F010);
        c("smlald", Kind::MediaMulLong, 0x07400010);
        c("smlaldx", Kind::MediaMulLong, 0x07400030);
        c("smlsld", Kind::MediaMulLong, 0x07400050);
        c("smlsldx", Kind::MediaMulLong, 0x07400070);
        c("smmla", Kind::MediaMul4, 0x07500010);
        c("smmlar", Kind::MediaMul4, 0x07500030);
        c("smmls", Kind::MediaMul4, 0x075000D0);
        c("smmlsr", Kind::MediaMul4, 0x075000F0);
        c("smmul", Kind::MediaMul3, 0x0750F010);
        c("smmulr", Kind::MediaMul3, 0x0750F030);
        c("usad8", Kind::MediaMul3, 0x0780F010);
        c("usada8", Kind::MediaMul4, 0x07800010);

        // Parallel add/subtract: cond 01100 op1 Rn Rd 1111 op2 1 Rm.
        const std::pair<const char *, uint32_t> prefixes[] = {{"s", 1}, {"q", 2}, {"sh", 3},
                                                              {"u", 5}, {"uq", 6}, {"uh", 7}};
        const std::pair<const char *, uint32_t> ops[] = {{"add16", 0}, {"asx", 1}, {"sax", 2},
                                                         {"sub16", 3}, {"add8", 4}, {"sub8", 7}};
        for (const auto &[p, op1] : prefixes) {
            for (const auto &[o, op2] : ops) {
                c(std::string(p) + o, Kind::Parallel, 0x06000F10 | (op1 << 20) | (op2 << 5));
            }
        }

        // Packing, unpacking, saturation and reversal.
        c("pkhbt", Kind::Pkh, 0x06800010);
        c("pkhtb", Kind::Pkh, 0x06800050);
        c("ssat", Kind::Ssat, 0x06A00010);
        c("usat", Kind::Usat, 0x06E00010);
        c("ssat16", Kind::Ssat16, 0x06A00F30);
        c("usat16", Kind::Usat16, 0x06E00F30);
        c("sxtab16", Kind::ExtendAdd, 0x06800070);
        c("sxtb16", Kind::Extend, 0x068F0070);
        c("sxtab", Kind::ExtendAdd, 0x06A00070);
        c("sxtb", Kind::Extend, 0x06AF0070);
        c("sxtah", Kind::ExtendAdd, 0x06B00070);
        c("sxth", Kind::Extend, 0x06BF0070);
        c("uxtab16", Kind::ExtendAdd, 0x06C00070);
        c("uxtb16", Kind::Extend, 0x06CF0070);
        c("uxtab", Kind::ExtendAdd, 0x06E00070);
        c("uxtb", Kind::Extend, 0x06EF0070);
        c("uxtah", Kind::ExtendAdd, 0x06F00070);
        c("uxth", Kind::Extend, 0x06FF0070);
        c("sel", Kind::Parallel, 0x06800FB0);
        c("rev", Kind::Rev, 0x06BF0F30);
        c("rev16", Kind::Rev, 0x06BF0FB0);
        c("rbit", Kind::Rev, 0x06FF0F30);
        c("revsh", Kind::Rev, 0x06FF0FB0);
        c("clz", Kind::Rev, 0x016F0F10);
        c("sbfx", Kind::Bfx, 0x07A00050);
        c("ubfx", Kind::Bfx, 0x07E00050);
        c("bfc", Kind::Bfc, 0x07C0001F);
        c("bfi", Kind::Bfi, 0x07C00010);

        // Status registers, hints and branches.
        c("mrs", Kind::Mrs, 0x010F0000);
        c("msr", Kind::Msr, 0x0120F000);
        c("nop", Kind::Hint, 0x0320F000);
        c("yield", Kind::Hint, 0x0320F001);
        c("wfe", Kind::Hint, 0x0320F002);
        c("wfi", Kind::Hint, 0x0320F003);
        c("sev", Kind::Hint, 0x0320F004);
        c("dbg", Kind::Dbg, 0x0320F0F0);
        c("bx", Kind::BxReg, 0x012FFF10);
        c("bxj", Kind::BxReg, 0x012FFF20);
        c("blx", Kind::Blx, 0x012FFF30);
        c("b", Kind::Branch, 0x0A000000);
        c("bl", Kind::Branch, 0x0B000000);

        // Single loads and stores: cond 01 I P U B W L Rn Rt offset.
        c("str", Kind::LdSt, 0x04000000);
        c("ldr", Kind::LdSt, 0x04100000);
        c("strb", Kind::LdSt, 0x04400000);
        c("ldrb", Kind::LdSt, 0x04500000);
        c("strt", Kind::LdStT, 0x04200000);
        c("ldrt", Kind::LdStT, 0x04300000);
        c("strbt", Kind::LdStT, 0x04600000);
        c("ldrbt", Kind::LdStT, 0x04700000);
        // Extra loads and stores: cond 000 P U I W L Rn Rt imm4H 1 op2 1 imm4L.
        c("strh", Kind::LdStExtra, 0x000000B0);
        c("ldrh", Kind::LdStExtra, 0x001000B0);
        c("ldrsb", Kind::LdStExtra, 0x001000D0);
        c("ldrsh", Kind::LdStExtra, 0x001000F0);
        c("strht", Kind::LdStExtraT, 0x000000B0);
        c("ldrht", Kind::LdStExtraT, 0x001000B0);
        c("ldrsbt", Kind::LdStExtraT, 0x001000D0);
        c("ldrsht", Kind::LdStExtraT, 0x001000F0);
        c("ldrd", Kind::LdStDual, 0x000000D0);
        c("strd", Kind::LdStDual, 0x000000F0);
        u("pld", Kind::Pld, 0xF450F000 | (1u << 24));
        u("pldw", Kind::Pld, 0xF410F000 | (1u << 24));
        u("pli", Kind::Pld, 0xF450F000);

        // Block transfers: cond 100 P U S W L Rn list. Stack-mode aliases map onto the same P/U.
        const std::pair<const char *, uint32_t> stm[] = {{"stmda", 0x0}, {"stmed", 0x0}, {"stm", 0x1},
                                                         {"stmia", 0x1}, {"stmea", 0x1}, {"stmdb", 0x2},
                                                         {"stmfd", 0x2}, {"stmib", 0x3}, {"stmfa", 0x3}};
        for (const auto &[m, pu] : stm) c(m, Kind::BlockTransfer, 0x08000000 | (pu << 23));
        const std::pair<const char *, uint32_t> ldm[] = {{"ldmda", 0x0}, {"ldmfa", 0x0}, {"ldm", 0x1},
                                                         {"ldmia", 0x1}, {"ldmfd", 0x1}, {"ldmdb", 0x2},
                                                         {"ldmea", 0x2}, {"ldmib", 0x3}, {"ldmed", 0x3}};
        for (const auto &[m, pu] : ldm) c(m, Kind::BlockTransfer, 0x08100000 | (pu << 23));
        c("push", Kind::Push, 0x092D0000);
        c("pop", Kind::Pop, 0x08BD0000);

        // Synchronization.
        c("swp", Kind::Swp, 0x01000090);
        c("swpb", Kind::Swp, 0x01400090);
        c("ldrex", Kind::Ldrex, 0x01900F9F);
        c("ldrexb", Kind::Ldrex, 0x01D00F9F);
        c("ldrexh", Kind::Ldrex, 0x01F00F9F);
        c("ldrexd", Kind::Ldrexd, 0x01B00F9F);
        c("strex", Kind::Strex, 0x01800F90);
        c("strexb", Kind::Strex, 0x01C00F90);
        c("strexh", Kind::Strex, 0x01E00F90);
        c("strexd", Kind::Strexd, 0x01A00F90);
        u("clrex", Kind::NoOperands, 0xF57FF01F);
        u("dsb", Kind::Barrier, 0xF57FF040);
        u("dmb", Kind::Barrier, 0xF57FF050);
        u("isb", Kind::Barrier, 0xF57FF060);

        // Exception generation and processor state.
        c("svc", Kind::Svc, 0x0F000000);
        c("swi", Kind::Svc, 0x0F000000);
        u("bkpt", Kind::Imm16Split, 0xE1200070);
        u("hvc", Kind::Imm16Split, 0xE1400070);
        u("udf", Kind::Imm16Split, 0xE7F000F0);
        c("smc", Kind::Smc, 0x01600070);
        c("eret", Kind::NoOperands, 0x0160006E);
        u("cps", Kind::Cps, 0xF1000000);
        u("cpsie", Kind::Cps, 0xF1080000);
        u("cpsid", Kind::Cps, 0xF10C0000);
        u("setend", Kind::Setend, 0xF1010000);
        const std::pair<const char *, uint32_t> pu4[] = {{"da", 0x0}, {"ia", 0x1}, {"db", 0x2}, {"ib", 0x3}};
        for (const auto &[m, pu] : pu4) {
            u(std::string("srs") + m, Kind::Srs, 0xF84D0500 | (pu << 23));
            u(std::string("rfe") + m, Kind::Rfe, 0xF8100A00 | (pu << 23));
        }
        u("srs", Kind::Srs, 0xF84D0500 | (1u << 23));
        u("rfe", Kind::Rfe, 0xF8100A00 | (1u << 23));

        // Generic coprocessor instructions; the `2` forms use the unconditional space.
        c("cdp", Kind::Cdp, 0x0E000000);
        u("cdp2", Kind::Cdp, 0xFE000000);
        c("mcr", Kind::McrMrc, 0x0E000010);
        u("mcr2", Kind::McrMrc, 0xFE000010);
        c("mrc", Kind::McrMrc, 0x0E100010);
        u("mrc2", Kind::McrMrc, 0xFE100010);
        c("mcrr", Kind::McrrMrrc, 0x0C400000);
        u("mcrr2", Kind::McrrMrrc, 0xFC400000);
        c("mrrc", Kind::McrrMrrc, 0x0C500000);
        u("mrrc2", Kind::McrrMrrc, 0xFC500000);
        c("stc", Kind::LdcStc, 0x0C000000);
        c("stcl", Kind::LdcStc, 0x0C400000);
        c("ldc", Kind::LdcStc, 0x0C100000);
        c("ldcl", Kind::LdcStc, 0x0C500000);
        u("stc2", Kind::LdcStc, 0xFC000000);
        u("stc2l", Kind::LdcStc, 0xFC400000);
        u("ldc2", Kind::LdcStc, 0xFC100000);
        u("ldc2l", Kind::LdcStc, 0xFC500000);

        // The code generator's zero-offset load/store spellings (`addrReg, reg`).
        u("ldind", Kind::CodegenLdSt, 0xE5900000);
        u("stind", Kind::CodegenLdSt, 0xE5800000);
        u("ldindb", Kind::CodegenLdSt, 0xE5D00000);
        u("stindb", Kind::CodegenLdSt, 0xE5C00000);
        u("ldindh", Kind::CodegenLdSt, 0xE1D000B0);
        u("stindh", Kind::CodegenLdSt, 0xE1C000B0);
        u("ldindsb", Kind::CodegenLdSt, 0xE1D000D0);
        u("ldindsh", Kind::CodegenLdSt, 0xE1D000F0);
        return t;
    }();
    return table;
}

int condCode(const std::string &suffix) {
    static const std::unordered_map<std::string, int> conds = {
        {"eq", 0x0}, {"ne", 0x1}, {"cs", 0x2}, {"hs", 0x2}, {"cc", 0x3}, {"lo", 0x3}, {"mi", 0x4}, {"pl", 0x5},
        {"vs", 0x6}, {"vc", 0x7}, {"hi", 0x8}, {"ls", 0x9}, {"ge", 0xA}, {"lt", 0xB}, {"gt", 0xC}, {"le", 0xD},
        {"al", 0xE},
    };
    auto it = conds.find(suffix);
    return it == conds.end() ? -1 : it->second;
}

struct Decoded {
    const Spec *spec = nullptr;
    std::string base;
    bool s = false;
    uint32_t cond = 0xE;
};

// Splits a UAL mnemonic into base + optional `s` + optional condition, preferring the longest
// base whose remaining suffix is valid for it.
Decoded decodeMnemonic(const std::string &m) {
    const Table &table = instructionTable();
    std::string badBase, badSuffix;
    for (size_t len = m.size(); len >= 1; len--) {
        std::string base = m.substr(0, len);
        auto it = table.find(base);
        if (it == table.end()) continue;
        const Spec &spec = it->second;
        std::string rest = m.substr(len);
        Decoded d;
        d.spec = &spec;
        d.base = base;
        if (spec.allowS && !rest.empty() && rest[0] == 's' && (rest.size() == 1 || condCode(rest.substr(1)) >= 0)) {
            d.s = true;
            rest = rest.substr(1);
        }
        if (rest.empty()) return d;
        int cc = condCode(rest);
        if (cc >= 0 && !spec.uncond) {
            d.cond = static_cast<uint32_t>(cc);
            return d;
        }
        if (badBase.empty()) {
            badBase = base;
            badSuffix = rest;
        }
    }
    if (!badBase.empty()) {
        const Spec &spec = table.at(badBase);
        if (spec.uncond && condCode(badSuffix) >= 0) fail("'" + badBase + "' can't take a condition code");
        fail("invalid suffix '" + badSuffix + "' on '" + badBase + "' in '" + m + "'");
    }
    fail("unknown instruction '" + m + "'");
}

// A shift operand: `lsl n`/`lsr n`/`asr n`/`ror n`/`rrx`, or a register amount (`lsl rs`).
struct Shift {
    uint32_t type = 0;
    uint32_t imm5 = 0;
    bool byReg = false;
    uint32_t rs = 0;
};

bool isShiftWord(const Syllable &s) {
    if (s.kind != SylKind::Symbol || s.sign != 0) return false;
    std::string l = toLower(s.text);
    return l == "lsl" || l == "lsr" || l == "asr" || l == "ror" || l == "rrx";
}

bool isShiftOperand(const Operand &op) { return !op.bracketed && !op.expr.empty() && isShiftWord(op.expr[0]); }

uint32_t parseNumber(const std::string &t) {
    uint64_t v = 0;
    bool hex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
    for (size_t i = hex ? 2 : 0; i < t.size(); i++) {
        int digit = std::isdigit(static_cast<unsigned char>(t[i])) ? t[i] - '0'
                                                                      : std::tolower(static_cast<unsigned char>(t[i])) - 'a' + 10;
        v = v * (hex ? 16 : 10) + static_cast<uint64_t>(digit);
        if (v > 0xFFFFFFFFull) fail("number '" + t + "' doesn't fit in 32 bits");
    }
    return static_cast<uint32_t>(v);
}

// Rotated 8-bit immediate (A5.2.4): imm12 = rot:imm8 with value = ROR(imm8, 2*rot); the
// smallest rotation is chosen. Returns false if `v` has no such form.
bool modifiedImmediate(uint32_t v, uint32_t &out) {
    for (uint32_t rot = 0; rot < 16; rot++) {
        uint32_t amount = 2 * rot;
        uint32_t imm8 = amount == 0 ? v : ((v << amount) | (v >> (32 - amount)));
        if (imm8 <= 0xFF) {
            out = (rot << 8) | imm8;
            return true;
        }
    }
    return false;
}

bool allDigits(const std::string &t) {
    return std::all_of(t.begin(), t.end(), [](char ch) { return std::isdigit(static_cast<unsigned char>(ch)) != 0; });
}

std::string hexStr(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

// Banked registers for MRS/MSR (banked): name -> R:SYSm.
const std::unordered_map<std::string, uint32_t> &bankedRegisters() {
    static const std::unordered_map<std::string, uint32_t> regs = {
        {"r8_usr", 0x00},  {"r9_usr", 0x01},  {"r10_usr", 0x02}, {"r11_usr", 0x03}, {"r12_usr", 0x04},
        {"sp_usr", 0x05},  {"lr_usr", 0x06},  {"r8_fiq", 0x08},  {"r9_fiq", 0x09},  {"r10_fiq", 0x0A},
        {"r11_fiq", 0x0B}, {"r12_fiq", 0x0C}, {"sp_fiq", 0x0D},  {"lr_fiq", 0x0E},  {"lr_irq", 0x10},
        {"sp_irq", 0x11},  {"lr_svc", 0x12},  {"sp_svc", 0x13},  {"lr_abt", 0x14},  {"sp_abt", 0x15},
        {"lr_und", 0x16},  {"sp_und", 0x17},  {"lr_mon", 0x1C},  {"sp_mon", 0x1D},  {"elr_hyp", 0x1E},
        {"sp_hyp", 0x1F},  {"spsr_fiq", 0x2E}, {"spsr_irq", 0x30}, {"spsr_svc", 0x32}, {"spsr_abt", 0x34},
        {"spsr_und", 0x36}, {"spsr_mon", 0x3C}, {"spsr_hyp", 0x3E},
    };
    return regs;
}

// Banked-register field bits: R (22), m1 (19:16), m (8).
uint32_t bankedBits(uint32_t rsysm) {
    return ((rsysm >> 5) << 22) | ((rsysm & 0xF) << 16) | (((rsysm >> 4) & 1) << 8) | 0x200;
}

// MSR destination: R (bit 22) and the 4-bit field mask (19:16), or -1.
int64_t msrFields(const std::string &lower) {
    if (lower == "apsr_nzcvq") return 0x8;
    if (lower == "apsr_g") return 0x4;
    if (lower == "apsr_nzcvqg") return 0xC;
    if (lower.size() < 6 || lower[4] != '_') return -1;
    std::string reg = lower.substr(0, 4);
    if (reg != "cpsr" && reg != "spsr") return -1;
    uint32_t mask = 0;
    for (char ch : lower.substr(5)) {
        uint32_t bit = ch == 'c' ? 1 : ch == 'x' ? 2 : ch == 's' ? 4 : ch == 'f' ? 8 : 0;
        if (bit == 0 || (mask & bit)) return -1;
        mask |= bit;
    }
    return (reg == "spsr" ? 0x10 : 0) | mask;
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
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                equates_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit32(evalExpr(e));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(evalExpr(e)));
                return;
            case Line::Dh:
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(evalExpr(e)));
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // Once `allowExternal_` is set, any local address reference, not just
    // an external one, needs a relocation.
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress, externalName, needsBaseShift);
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

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress, std::string *externalName,
                             bool *needsBaseShift) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group, externalName, needsBaseShift);
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        if (coreReg(toLower(syl.text)) >= 0) fail("register '" + syl.text + "' can't be used as a value here");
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

    // An absolute value for a field no relocation can patch.
    uint32_t evalConst(const std::vector<Syllable> &syls) {
        std::string ext;
        bool shift = false;
        uint32_t v = evalExpr(syls, &ext, &shift);
        if (stage_ == 2 && (!ext.empty() || shift)) {
            fail("'" + sylText(syls) + "' is an address that needs a relocation this instruction can't carry");
        }
        return v;
    }

    // A PC-relative target: returns target - (this instruction + 8).
    int64_t evalPcRelative(const std::vector<Syllable> &syls) {
        std::string ext;
        uint32_t target = evalExpr(syls, &ext);
        if (stage_ == 2 && !ext.empty()) fail("PC-relative reference to external symbol '" + ext + "' isn't supported");
        return static_cast<int64_t>(static_cast<int32_t>(target - (orgBase_ + offset_ + 8)));
    }

    // Range failures depend on label values, which are only final in the second pass.
    void rangeFail(const std::string &msg) {
        if (stage_ == 2) fail(msg);
    }

    void emit32(uint32_t v) {
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
        offset_ += 4;
    }
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint16_t v) {
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        offset_ += 2;
    }

    // --- operand helpers ---------------------------------------------------
    [[noreturn]] void operandFail(size_t i, const Operand &op, const std::string &what) {
        fail("'" + mn_ + "' operand " + std::to_string(i + 1) + " must be " + what + ", not '" + opText(op) + "'");
    }

    void count(const std::vector<Operand> &ops, size_t lo, size_t hi, const std::string &shape) {
        if (ops.size() < lo || ops.size() > hi) fail("'" + mn_ + "' takes '" + shape + "'");
    }

    static int plainReg(const Operand &op) {
        if (op.bracketed || op.expr.size() != 1 || op.expr[0].sign != 0) return -1;
        return sylReg(op.expr[0]);
    }

    uint32_t reg(const std::vector<Operand> &ops, size_t i) {
        int r = plainReg(ops.at(i));
        if (r < 0) operandFail(i, ops[i], "a core register (r0-r15)");
        return static_cast<uint32_t>(r);
    }

    uint32_t imm(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        if (op.bracketed || plainReg(op) >= 0 || isShiftOperand(op)) operandFail(i, op, "an immediate");
        return evalConst(op.expr);
    }

    uint32_t immRange(const std::vector<Operand> &ops, size_t i, uint32_t lo, uint32_t hi) {
        uint32_t v = imm(ops, i);
        if (v < lo || v > hi) {
            rangeFail("'" + mn_ + "' operand " + std::to_string(i + 1) + " value " + std::to_string(static_cast<int32_t>(v)) +
                      " is out of range " + std::to_string(lo) + ".." + std::to_string(hi));
            return lo;
        }
        return v;
    }

    uint32_t modImm(uint32_t v) {
        uint32_t enc = 0;
        if (!modifiedImmediate(v, enc)) {
            rangeFail("immediate " + hexStr(v) + " can't be encoded as a rotated 8-bit constant");
        }
        return enc;
    }

    Shift parseShift(const std::vector<Syllable> &syls, size_t start, bool allowReg) {
        Shift sh;
        std::string name = toLower(syls.at(start).text);
        std::vector<Syllable> rest(syls.begin() + static_cast<long>(start) + 1, syls.end());
        if (name == "rrx") {
            if (!rest.empty()) fail("'rrx' takes no shift amount");
            sh.type = 3;
            return sh;
        }
        sh.type = name == "lsl" ? 0 : name == "lsr" ? 1 : name == "asr" ? 2 : 3;
        if (rest.empty()) fail("'" + name + "' needs a shift amount");
        if (rest.size() == 1 && rest[0].sign == 0 && sylReg(rest[0]) >= 0) {
            if (!allowReg) fail("a register-specified shift isn't allowed here ('" + name + " " + rest[0].text + "')");
            sh.byReg = true;
            sh.rs = static_cast<uint32_t>(sylReg(rest[0]));
            return sh;
        }
        uint32_t amount = evalConst(rest);
        uint32_t lo = sh.type == 0 ? 0 : 1, hi = (sh.type == 1 || sh.type == 2) ? 32 : 31;
        if (amount < lo || amount > hi) {
            rangeFail("'" + name + "' shift amount " + std::to_string(static_cast<int32_t>(amount)) + " is out of range " +
                 std::to_string(lo) + ".." + std::to_string(hi));
        }
        sh.imm5 = amount & 0x1F;
        return sh;
    }

    // Shifter operand bits for a register operand2: imm5 type 0 Rm, or Rs 0 type 1 Rm.
    static uint32_t shiftBits(const Shift &sh, uint32_t rm) {
        if (sh.byReg) return (sh.rs << 8) | (sh.type << 5) | (1u << 4) | rm;
        return (sh.imm5 << 7) | (sh.type << 5) | rm;
    }

    // Data-processing operand2 at ops[i] (plus an optional shift operand after it).
    uint32_t operand2(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        int rm = plainReg(op);
        if (rm >= 0) {
            Shift sh;
            if (i + 1 < ops.size()) {
                if (!isShiftOperand(ops[i + 1])) operandFail(i + 1, ops[i + 1], "a shift (lsl/lsr/asr/ror n, rrx)");
                sh = parseShift(ops[i + 1].expr, 0, true);
            }
            return shiftBits(sh, static_cast<uint32_t>(rm));
        }
        if (i + 1 < ops.size()) fail("'" + mn_ + "': an immediate operand2 can't be shifted");
        return (1u << 25) | modImm(imm(ops, i));
    }

    // --- memory operands ---------------------------------------------------
    enum class AddrMode { Word, Extra, Dual, Copro, Preload, PostOnly, PostOnlyExtra };

    struct Address {
        uint32_t rn = 0;
        bool p = true, u = true, w = false;
        bool regOffset = false;
        uint32_t offset = 0;  // immediate magnitude
        uint32_t rm = 0;
        Shift shift;
        bool unindexed = false;  // LDC/STC `[rn], option N`
    };

    Address parseAddress(const std::vector<Operand> &ops, size_t i, AddrMode mode) {
        Address a;
        const Operand &op = ops.at(i);
        bool allowShift = mode == AddrMode::Word || mode == AddrMode::Preload || mode == AddrMode::PostOnly;
        bool allowReg = mode != AddrMode::Copro;
        bool postOnly = mode == AddrMode::PostOnly || mode == AddrMode::PostOnlyExtra;

        if (!op.bracketed) {
            if (postOnly) operandFail(i, op, "a post-indexed address '[rn], offset'");
            if (plainReg(op) >= 0 || isShiftOperand(op)) operandFail(i, op, "an address ('[rn...]' or a label)");
            if (i + 1 != ops.size()) fail("'" + mn_ + "': a PC-relative label operand takes no offset");
            int64_t off = evalPcRelative(op.expr);
            a.rn = 15;
            a.u = off >= 0;
            a.offset = static_cast<uint32_t>(off < 0 ? -off : off);
            checkOffset(a, mode);
            return a;
        }
        if (!op.prefix.empty() && op.prefix != "wb") fail("unknown address prefix '" + op.prefix + "' (expected 'wb')");
        const auto &syls = op.expr;
        if (syls[0].sign != 0 || sylReg(syls[0]) < 0) {
            fail("'" + opText(op) + "' must start with a base register");
        }
        a.rn = static_cast<uint32_t>(sylReg(syls[0]));
        bool inside = syls.size() > 1;
        if (inside) {
            if (syls[1].sign == 0) fail("expected '+' or '-' after the base register in '" + opText(op) + "'");
            if (sylReg(syls[1]) >= 0) {
                if (!allowReg) fail("'" + mn_ + "' has no register-offset form");
                a.regOffset = true;
                a.u = syls[1].sign == '+';
                a.rm = static_cast<uint32_t>(sylReg(syls[1]));
                if (syls.size() > 2) {
                    if (!isShiftWord(syls[2])) fail("expected a shift after the offset register in '" + opText(op) + "'");
                    if (!allowShift) fail("'" + mn_ + "' has no scaled-register offset");
                    a.shift = parseShift(syls, 2, false);
                }
            } else {
                std::vector<Syllable> rest(syls.begin() + 1, syls.end());
                int32_t v = static_cast<int32_t>(evalConst(rest));
                a.u = v > 0 || (v == 0 && syls[1].sign == '+');
                a.offset = static_cast<uint32_t>(v < 0 ? -static_cast<int64_t>(v) : v);
            }
        }

        if (i + 1 < ops.size()) {
            // Post-indexed: [rn], offset{, shift}.
            if (inside || !op.prefix.empty()) fail("a post-indexed address can't also have an offset or 'wb' in its brackets");
            if (mode == AddrMode::Preload) fail("'" + mn_ + "' has no post-indexed form");
            a.p = false;
            a.w = postOnly;
            const Operand &off = ops[i + 1];
            if (off.bracketed) operandFail(i + 1, off, "a post-index offset");
            if (mode == AddrMode::Copro && sylIs(off.expr[0], "option")) {
                std::vector<Syllable> rest(off.expr.begin() + 1, off.expr.end());
                if (rest.empty()) fail("'option' needs a value");
                if (i + 2 != ops.size()) fail("'" + mn_ + "': too many operands");
                uint32_t v = evalConst(rest);
                if (v > 255) rangeFail("coprocessor option " + std::to_string(v) + " is out of range 0..255");
                a.unindexed = true;
                a.offset = v & 0xFF;
                return a;
            }
            if (off.expr.size() == 1 && sylReg(off.expr[0]) >= 0) {
                if (!allowReg) fail("'" + mn_ + "' has no register-offset form");
                a.regOffset = true;
                a.u = off.expr[0].sign != '-';
                a.rm = static_cast<uint32_t>(sylReg(off.expr[0]));
                if (i + 2 < ops.size()) {
                    if (!allowShift) fail("'" + mn_ + "' has no scaled-register offset");
                    if (!isShiftOperand(ops[i + 2])) operandFail(i + 2, ops[i + 2], "a shift (lsl/lsr/asr/ror n, rrx)");
                    a.shift = parseShift(ops[i + 2].expr, 0, false);
                    if (i + 3 != ops.size()) fail("'" + mn_ + "': too many operands");
                }
            } else {
                if (i + 2 != ops.size()) fail("'" + mn_ + "': too many operands");
                if (isShiftOperand(off)) operandFail(i + 1, off, "a post-index offset");
                int32_t v = static_cast<int32_t>(evalConst(off.expr));
                a.u = v > 0 || (v == 0 && off.expr[0].sign != '-');
                a.offset = static_cast<uint32_t>(v < 0 ? -static_cast<int64_t>(v) : v);
            }
        } else {
            a.w = op.prefix == "wb";
            if (postOnly) {
                if (inside || a.w) fail("'" + mn_ + "' only has a post-indexed form ('[rn], offset')");
                a.p = false;
                a.w = true;
            }
            if (mode == AddrMode::Preload && a.w) fail("'" + mn_ + "' has no writeback form");
        }
        checkOffset(a, mode);
        return a;
    }

    void checkOffset(const Address &a, AddrMode mode) {
        if (a.regOffset || a.unindexed) return;
        uint32_t max = (mode == AddrMode::Word || mode == AddrMode::Preload || mode == AddrMode::PostOnly) ? 4095
                       : mode == AddrMode::Copro                                                      ? 1020
                                                                                                      : 255;
        if (a.offset > max) rangeFail("offset " + std::to_string(a.offset) + " is out of range -" + std::to_string(max) + ".." + std::to_string(max));
        if (mode == AddrMode::Copro && (a.offset & 3)) rangeFail("coprocessor offset " + std::to_string(a.offset) + " isn't a multiple of 4");
    }

    // P U - W bits and Rn, shared by every load/store format.
    static uint32_t addrCommon(const Address &a) {
        return (a.p ? 1u << 24 : 0) | (a.u ? 1u << 23 : 0) | (a.w ? 1u << 21 : 0) | (a.rn << 16);
    }

    uint32_t wordAddrBits(const Address &a) {
        uint32_t bits = addrCommon(a);
        if (a.regOffset) return bits | (1u << 25) | shiftBits(a.shift, a.rm);
        return bits | a.offset;
    }

    static uint32_t extraAddrBits(const Address &a) {
        uint32_t bits = addrCommon(a);
        if (a.regOffset) return bits | a.rm;
        return bits | (1u << 22) | ((a.offset >> 4) << 8) | (a.offset & 0xF);
    }

    uint32_t coproc(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        std::string t = op.expr.size() == 1 && !op.bracketed && op.expr[0].sign == 0 ? toLower(op.expr[0].text) : "";
        if (t.size() >= 2 && t.size() <= 3 && t[0] == 'p' && allDigits(t.substr(1))) {
            int n = std::stoi(t.substr(1));
            if (n <= 15) {
                if (n == 10 || n == 11) {
                    fail("coprocessors p10/p11 are the VFP/Advanced SIMD space, which this target doesn't model");
                }
                return static_cast<uint32_t>(n);
            }
        }
        operandFail(i, op, "a coprocessor (p0-p15)");
    }

    uint32_t creg(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        std::string t = op.expr.size() == 1 && !op.bracketed && op.expr[0].sign == 0 ? toLower(op.expr[0].text) : "";
        if (t.size() >= 2 && t.size() <= 3 && t[0] == 'c' && allDigits(t.substr(1))) {
            int n = std::stoi(t.substr(1));
            if (n <= 15) return static_cast<uint32_t>(n);
        }
        operandFail(i, op, "a coprocessor register (c0-c15)");
    }

    // One register-list entry: `rX` or the range `rA-rB`.
    uint32_t regListEntry(const Operand &op, size_t i) {
        const auto &s = op.expr;
        if (!op.bracketed && s.size() == 1 && s[0].sign == 0 && sylReg(s[0]) >= 0) return 1u << sylReg(s[0]);
        if (!op.bracketed && s.size() == 2 && s[0].sign == 0 && sylReg(s[0]) >= 0 && s[1].sign == '-' && sylReg(s[1]) >= 0) {
            int lo = sylReg(s[0]), hi = sylReg(s[1]);
            if (lo > hi) fail("register range '" + opText(op) + "' runs backwards");
            uint32_t bits = 0;
            for (int r = lo; r <= hi; r++) bits |= 1u << r;
            return bits;
        }
        operandFail(i, op, "a register or register range (rA-rB)");
    }

    uint32_t regList(const std::vector<Operand> &ops, size_t from, size_t to) {
        if (from >= to) fail("'" + mn_ + "' needs at least one register in its list");
        uint32_t bits = 0;
        for (size_t i = from; i < to; i++) bits |= regListEntry(ops[i], i);
        return bits;
    }

    // --- encoders ------------------------------------------------------------
    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        mn_ = mnemonic;
        Decoded d = decodeMnemonic(mnemonic);
        const Spec &spec = *d.spec;
        uint32_t c = spec.uncond ? 0 : d.cond << 28;
        uint32_t s = d.s ? 1u << 20 : 0;
        uint32_t b = spec.bits;

        switch (spec.kind) {
            case Kind::DPArith: {
                size_t core = ops.size() - (!ops.empty() && isShiftOperand(ops.back()) ? 1 : 0);
                if (core == 3) {
                    emit32(c | b | s | (reg(ops, 1) << 16) | (reg(ops, 0) << 12) | operand2(ops, 2));
                } else if (core == 2) {
                    emit32(c | b | s | (reg(ops, 0) << 16) | (reg(ops, 0) << 12) | operand2(ops, 1));
                } else {
                    fail("'" + mn_ + "' takes 'rd, rn, operand2' or 'rd, operand2'");
                }
                return;
            }
            case Kind::DPMove: {
                count(ops, 2, 3, "rd, operand2");
                uint32_t rd = reg(ops, 0);
                if (d.base == "mov" && !d.s && ops.size() == 2 && plainReg(ops[1]) < 0 && !ops[1].bracketed) {
                    uint32_t v = imm(ops, 1), enc = 0;
                    if (!modifiedImmediate(v, enc) && v <= 0xFFFF) {
                        emit32(c | 0x03000000 | ((v >> 12) << 16) | (rd << 12) | (v & 0xFFF));
                        return;
                    }
                }
                emit32(c | b | s | (rd << 12) | operand2(ops, 1));
                return;
            }
            case Kind::DPTest:
                count(ops, 2, 3, "rn, operand2");
                emit32(c | b | (reg(ops, 0) << 16) | operand2(ops, 1));
                return;
            case Kind::ShiftAlias: {
                count(ops, 3, 3, "rd, rm, amount|rs");
                std::vector<Syllable> syls{{0, SylKind::Symbol, d.base, {}}};
                syls.insert(syls.end(), ops[2].expr.begin(), ops[2].expr.end());
                if (ops[2].bracketed) operandFail(2, ops[2], "a shift amount or register");
                Shift sh = parseShift(syls, 0, true);
                emit32(c | 0x01A00000 | s | (reg(ops, 0) << 12) | shiftBits(sh, reg(ops, 1)));
                return;
            }
            case Kind::Rrx:
                count(ops, 2, 2, "rd, rm");
                emit32(c | 0x01A00060 | s | (reg(ops, 0) << 12) | reg(ops, 1));
                return;
            case Kind::Adr: {
                count(ops, 2, 2, "rd, label");
                uint32_t rd = reg(ops, 0);
                if (ops[1].bracketed || plainReg(ops[1]) >= 0) operandFail(1, ops[1], "a label");
                int64_t off = evalPcRelative(ops[1].expr);
                uint32_t base = off >= 0 ? 0x028F0000 : 0x024F0000;
                emit32(c | base | (rd << 12) | modImm(static_cast<uint32_t>(off >= 0 ? off : -off)));
                return;
            }
            case Kind::MovW:
            case Kind::MovT:
                count(ops, 2, 2, "rd, imm16|label");
                encodeMovWT(c, b, spec.kind == Kind::MovT, ops);
                return;
            case Kind::Mul: {
                count(ops, 2, 3, "{rd,} rn, rm");
                uint32_t rd = reg(ops, 0), rn = ops.size() == 3 ? reg(ops, 1) : rd, rm = reg(ops, ops.size() - 1);
                emit32(c | b | s | (rd << 16) | (rm << 8) | rn);
                return;
            }
            case Kind::Mla:
                count(ops, 4, 4, "rd, rn, rm, ra");
                emit32(c | b | s | (reg(ops, 0) << 16) | (reg(ops, 3) << 12) | (reg(ops, 2) << 8) | reg(ops, 1));
                return;
            case Kind::MulLong:
            case Kind::HalfMulLong:
                count(ops, 4, 4, "rdlo, rdhi, rn, rm");
                emit32(c | b | s | (reg(ops, 1) << 16) | (reg(ops, 0) << 12) | (reg(ops, 3) << 8) | reg(ops, 2));
                return;
            case Kind::HalfMul4:
            case Kind::MediaMul4:
                count(ops, 4, 4, "rd, rn, rm, ra");
                emit32(c | b | (reg(ops, 0) << 16) | (reg(ops, 3) << 12) | (reg(ops, 2) << 8) | reg(ops, 1));
                return;
            case Kind::HalfMul3:
            case Kind::MediaMul3:
                count(ops, 3, 3, "rd, rn, rm");
                emit32(c | b | (reg(ops, 0) << 16) | (reg(ops, 2) << 8) | reg(ops, 1));
                return;
            case Kind::MediaMulLong:
                count(ops, 4, 4, "rdlo, rdhi, rn, rm");
                emit32(c | b | (reg(ops, 1) << 16) | (reg(ops, 0) << 12) | (reg(ops, 3) << 8) | reg(ops, 2));
                return;
            case Kind::Sat3:
                count(ops, 3, 3, "rd, rm, rn");
                emit32(c | b | (reg(ops, 2) << 16) | (reg(ops, 0) << 12) | reg(ops, 1));
                return;
            case Kind::Parallel:
                count(ops, 3, 3, "rd, rn, rm");
                emit32(c | b | (reg(ops, 1) << 16) | (reg(ops, 0) << 12) | reg(ops, 2));
                return;
            case Kind::Pkh:
                encodePkh(c, d.base == "pkhtb", ops);
                return;
            case Kind::Ssat:
            case Kind::Usat: {
                count(ops, 3, 4, "rd, sat, rn{, lsl n | asr n}");
                bool sgn = spec.kind == Kind::Ssat;
                uint32_t sat = sgn ? immRange(ops, 1, 1, 32) - 1 : immRange(ops, 1, 0, 31);
                uint32_t shiftField = 0;
                if (ops.size() == 4) {
                    if (!isShiftOperand(ops[3])) operandFail(3, ops[3], "'lsl n' or 'asr n'");
                    Shift sh = parseShift(ops[3].expr, 0, false);
                    if (sh.type != 0 && sh.type != 2) operandFail(3, ops[3], "'lsl n' or 'asr n'");
                    shiftField = (sh.imm5 << 7) | ((sh.type == 2 ? 1u : 0u) << 6);
                }
                emit32(c | b | (sat << 16) | (reg(ops, 0) << 12) | shiftField | reg(ops, 2));
                return;
            }
            case Kind::Ssat16:
            case Kind::Usat16: {
                count(ops, 3, 3, "rd, sat, rn");
                uint32_t sat = spec.kind == Kind::Ssat16 ? immRange(ops, 1, 1, 16) - 1 : immRange(ops, 1, 0, 15);
                emit32(c | b | (sat << 16) | (reg(ops, 0) << 12) | reg(ops, 2));
                return;
            }
            case Kind::Extend:
                count(ops, 2, 3, "rd, rm{, ror 8|16|24}");
                emit32(c | b | (reg(ops, 0) << 12) | rotation(ops, 2) | reg(ops, 1));
                return;
            case Kind::ExtendAdd:
                count(ops, 3, 4, "rd, rn, rm{, ror 8|16|24}");
                emit32(c | b | (reg(ops, 1) << 16) | (reg(ops, 0) << 12) | rotation(ops, 3) | reg(ops, 2));
                return;
            case Kind::Rev:
                count(ops, 2, 2, "rd, rm");
                emit32(c | b | (reg(ops, 0) << 12) | reg(ops, 1));
                return;
            case Kind::Bfx: {
                count(ops, 4, 4, "rd, rn, lsb, width");
                uint32_t lsb = immRange(ops, 2, 0, 31);
                uint32_t width = immRange(ops, 3, 1, 32 - lsb);
                emit32(c | b | ((width - 1) << 16) | (reg(ops, 0) << 12) | (lsb << 7) | reg(ops, 1));
                return;
            }
            case Kind::Bfc:
            case Kind::Bfi: {
                bool bfi = spec.kind == Kind::Bfi;
                count(ops, bfi ? 4 : 3, bfi ? 4 : 3, bfi ? "rd, rn, lsb, width" : "rd, lsb, width");
                size_t at = bfi ? 2 : 1;
                uint32_t lsb = immRange(ops, at, 0, 31);
                uint32_t width = immRange(ops, at + 1, 1, 32 - lsb);
                emit32(c | b | ((lsb + width - 1) << 16) | (reg(ops, 0) << 12) | (lsb << 7) | (bfi ? reg(ops, 1) : 0));
                return;
            }
            case Kind::Mrs:
                encodeMrs(c, ops);
                return;
            case Kind::Msr:
                encodeMsr(c, ops);
                return;
            case Kind::Hint:
            case Kind::NoOperands:
                count(ops, 0, 0, "no operands");
                emit32(c | b);
                return;
            case Kind::Dbg:
                count(ops, 1, 1, "option");
                emit32(c | b | immRange(ops, 0, 0, 15));
                return;
            case Kind::BxReg:
                count(ops, 1, 1, "rm");
                emit32(c | b | reg(ops, 0));
                return;
            case Kind::Branch:
                count(ops, 1, 1, "label");
                encodeBranch(c | b, false, ops);
                return;
            case Kind::Blx:
                count(ops, 1, 1, "rm | label");
                if (plainReg(ops[0]) >= 0) {
                    emit32(c | b | reg(ops, 0));
                } else {
                    if (d.cond != 0xE) fail("'blx label' can't take a condition code");
                    encodeBranch(0xFA000000, true, ops);
                }
                return;
            case Kind::LdSt:
            case Kind::LdStT: {
                if (ops.size() < 2) fail("'" + mn_ + "' takes 'rt, address'");
                if ((b & (1u << 20)) == 0 && !ops[1].bracketed) fail("'" + mn_ + "' has no PC-relative label form");
                Address a = parseAddress(ops, 1, spec.kind == Kind::LdStT ? AddrMode::PostOnly : AddrMode::Word);
                emit32(c | b | wordAddrBits(a) | (reg(ops, 0) << 12));
                return;
            }
            case Kind::LdStExtra:
            case Kind::LdStExtraT: {
                if (ops.size() < 2) fail("'" + mn_ + "' takes 'rt, address'");
                if ((b & (1u << 20)) == 0 && !ops[1].bracketed) fail("'" + mn_ + "' has no PC-relative label form");
                Address a = parseAddress(ops, 1, spec.kind == Kind::LdStExtraT ? AddrMode::PostOnlyExtra : AddrMode::Extra);
                emit32(c | b | extraAddrBits(a) | (reg(ops, 0) << 12));
                return;
            }
            case Kind::LdStDual: {
                if (ops.size() < 3) fail("'" + mn_ + "' takes 'rt, rt2, address'");
                uint32_t rt = reg(ops, 0), rt2 = reg(ops, 1);
                if ((rt & 1) || rt == 14) fail("'" + mn_ + "' needs an even first register other than lr, not '" + opText(ops[0]) + "'");
                if (rt2 != rt + 1) fail("'" + mn_ + "' second register must be r" + std::to_string(rt + 1));
                bool isStore = d.base == "strd";
                if (isStore && !ops[2].bracketed) fail("'strd' has no PC-relative label form");
                Address a = parseAddress(ops, 2, AddrMode::Dual);
                emit32(c | b | extraAddrBits(a) | (rt << 12));
                return;
            }
            case Kind::Pld: {
                count(ops, 1, 2, "address");
                Address a = parseAddress(ops, 0, AddrMode::Preload);
                if (a.rn == 15 && d.base == "pldw") fail("'pldw' has no PC-relative form");
                uint32_t bits = b | (a.u ? 1u << 23 : 0) | (a.rn << 16);
                if (a.regOffset) {
                    bits |= (1u << 25) | shiftBits(a.shift, a.rm);
                } else {
                    bits |= a.offset;
                }
                emit32(bits);
                return;
            }
            case Kind::BlockTransfer:
                encodeBlock(c, b, ops);
                return;
            case Kind::Push:
            case Kind::Pop: {
                uint32_t list = regList(ops, 0, ops.size());
                if ((list & (list - 1)) == 0) {
                    uint32_t rt = 0;
                    while (!(list & (1u << rt))) rt++;
                    emit32(c | (spec.kind == Kind::Push ? 0x052D0004u : 0x049D0004u) | (rt << 12));
                } else {
                    emit32(c | b | list);
                }
                return;
            }
            case Kind::Swp: {
                count(ops, 3, 3, "rt, rt2, [rn]");
                emit32(c | b | (bareBase(ops, 2) << 16) | (reg(ops, 0) << 12) | reg(ops, 1));
                return;
            }
            case Kind::Ldrex:
                count(ops, 2, 2, "rt, [rn]");
                emit32(c | b | (bareBase(ops, 1) << 16) | (reg(ops, 0) << 12));
                return;
            case Kind::Ldrexd: {
                count(ops, 3, 3, "rt, rt2, [rn]");
                uint32_t rt = reg(ops, 0);
                if ((rt & 1) || rt == 14) fail("'" + mn_ + "' needs an even first register other than lr, not '" + opText(ops[0]) + "'");
                if (reg(ops, 1) != rt + 1) fail("'" + mn_ + "' second register must be r" + std::to_string(rt + 1));
                emit32(c | b | (bareBase(ops, 2) << 16) | (rt << 12));
                return;
            }
            case Kind::Strex:
                count(ops, 3, 3, "rd, rt, [rn]");
                emit32(c | b | (bareBase(ops, 2) << 16) | (reg(ops, 0) << 12) | reg(ops, 1));
                return;
            case Kind::Strexd: {
                count(ops, 4, 4, "rd, rt, rt2, [rn]");
                uint32_t rt = reg(ops, 1);
                if ((rt & 1) || rt == 14) fail("'" + mn_ + "' needs an even first data register other than lr, not '" + opText(ops[1]) + "'");
                if (reg(ops, 2) != rt + 1) fail("'" + mn_ + "' second data register must be r" + std::to_string(rt + 1));
                emit32(c | b | (bareBase(ops, 3) << 16) | (reg(ops, 0) << 12) | rt);
                return;
            }
            case Kind::Barrier:
                count(ops, 0, 1, "{option}");
                emit32(b | (ops.empty() ? 0xF : barrierOption(ops[0], d.base)));
                return;
            case Kind::Svc:
                count(ops, 1, 1, "imm24");
                emit32(c | b | immRange(ops, 0, 0, 0xFFFFFF));
                return;
            case Kind::Imm16Split: {
                count(ops, 1, 1, "imm16");
                uint32_t v = immRange(ops, 0, 0, 0xFFFF);
                emit32(b | ((v >> 4) << 8) | (v & 0xF));
                return;
            }
            case Kind::Smc:
                count(ops, 1, 1, "imm4");
                emit32(c | b | immRange(ops, 0, 0, 15));
                return;
            case Kind::Cps:
                encodeCps(b, d.base, ops);
                return;
            case Kind::Setend: {
                count(ops, 1, 1, "be|le");
                std::string e = plainWord(ops[0]);
                if (e != "be" && e != "le") operandFail(0, ops[0], "'be' or 'le'");
                emit32(b | (e == "be" ? 1u << 9 : 0));
                return;
            }
            case Kind::Srs: {
                count(ops, 2, 2, "{wb} sp, mode");
                const auto &e = ops[0].expr;
                bool wb = !ops[0].bracketed && e.size() == 2 && sylIs(e[0], "wb");
                const Syllable &base = e.back();
                if (ops[0].bracketed || (e.size() != 1 && !wb) || base.sign != 0 || sylReg(base) != 13) {
                    operandFail(0, ops[0], "'sp' or 'wb sp'");
                }
                emit32(b | (wb ? 1u << 21 : 0) | immRange(ops, 1, 0, 31));
                return;
            }
            case Kind::Rfe: {
                count(ops, 1, 1, "{wb} rn");
                bool wb = false;
                uint32_t rn = baseWithWriteback(ops, 0, wb);
                emit32(b | (wb ? 1u << 21 : 0) | (rn << 16));
                return;
            }
            case Kind::Cdp: {
                count(ops, 6, 6, "coproc, opc1, crd, crn, crm, opc2");
                uint32_t opc2 = immRange(ops, 5, 0, 7);
                emit32(c | b | (immRange(ops, 1, 0, 15) << 20) | (creg(ops, 3) << 16) | (creg(ops, 2) << 12) |
                       (coproc(ops, 0) << 8) | (opc2 << 5) | creg(ops, 4));
                return;
            }
            case Kind::McrMrc: {
                count(ops, 5, 6, "coproc, opc1, rt, crn, crm{, opc2}");
                uint32_t rt;
                if ((b & (1u << 20)) && plainWord(ops[2]) == "apsr_nzcv") {
                    rt = 15;
                } else {
                    rt = reg(ops, 2);
                }
                uint32_t opc2 = ops.size() == 6 ? immRange(ops, 5, 0, 7) : 0;
                emit32(c | b | (immRange(ops, 1, 0, 7) << 21) | (creg(ops, 3) << 16) | (rt << 12) |
                       (coproc(ops, 0) << 8) | (opc2 << 5) | creg(ops, 4));
                return;
            }
            case Kind::McrrMrrc:
                count(ops, 5, 5, "coproc, opc1, rt, rt2, crm");
                emit32(c | b | (reg(ops, 3) << 16) | (reg(ops, 2) << 12) | (coproc(ops, 0) << 8) |
                       (immRange(ops, 1, 0, 15) << 4) | creg(ops, 4));
                return;
            case Kind::LdcStc: {
                if (ops.size() < 3) fail("'" + mn_ + "' takes 'coproc, crd, address'");
                uint32_t cp = coproc(ops, 0), crd = creg(ops, 1);
                bool isStore = (b & (1u << 20)) == 0;
                if (isStore && !ops[2].bracketed) fail("'" + mn_ + "' has no PC-relative label form");
                Address a = parseAddress(ops, 2, AddrMode::Copro);
                uint32_t bits = c | b | (cp << 8) | (crd << 12) | (a.rn << 16);
                if (a.unindexed) {
                    bits |= (1u << 23) | a.offset;
                } else {
                    if (!a.p) a.w = true;
                    bits |= addrCommon(a) | (a.offset >> 2);
                }
                emit32(bits);
                return;
            }
            case Kind::CodegenLdSt:
                count(ops, 2, 2, "addrReg, reg");
                emit32(b | (reg(ops, 0) << 16) | (reg(ops, 1) << 12));
                return;
        }
    }

    static std::string plainWord(const Operand &op) {
        if (op.bracketed || op.expr.size() != 1 || op.expr[0].sign != 0 || op.expr[0].kind != SylKind::Symbol) return "";
        return toLower(op.expr[0].text);
    }

    // `[rn]` with no offset, the only address the exclusive and swap instructions take.
    uint32_t bareBase(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        if (!op.bracketed || !op.prefix.empty() || op.expr.size() != 1 || sylReg(op.expr[0]) < 0 || op.expr[0].sign != 0) {
            operandFail(i, op, "'[rn]' with no offset");
        }
        return static_cast<uint32_t>(sylReg(op.expr[0]));
    }

    // `rn` or `wb rn`.
    uint32_t baseWithWriteback(const std::vector<Operand> &ops, size_t i, bool &wb) {
        const Operand &op = ops.at(i);
        const auto &e = op.expr;
        wb = !op.bracketed && e.size() == 2 && sylIs(e[0], "wb");
        if (op.bracketed || (e.size() != 1 && !wb) || e.back().sign != 0 || sylReg(e.back()) < 0) {
            operandFail(i, op, "a base register 'rn' or 'wb rn'");
        }
        return static_cast<uint32_t>(sylReg(e.back()));
    }

    uint32_t rotation(const std::vector<Operand> &ops, size_t i) {
        if (ops.size() <= i) return 0;
        const Operand &op = ops[i];
        if (!isShiftOperand(op) || toLower(op.expr[0].text) != "ror" || op.expr.size() < 2) {
            operandFail(i, op, "'ror 8', 'ror 16' or 'ror 24'");
        }
        std::vector<Syllable> rest(op.expr.begin() + 1, op.expr.end());
        uint32_t r = evalConst(rest);
        if (r != 0 && r != 8 && r != 16 && r != 24) fail("rotation " + std::to_string(r) + " must be 0, 8, 16 or 24");
        return (r / 8) << 10;
    }

    void encodePkh(uint32_t c, bool tb, const std::vector<Operand> &ops) {
        count(ops, 3, 4, tb ? "rd, rn, rm{, asr n}" : "rd, rn, rm{, lsl n}");
        uint32_t rd = reg(ops, 0), rn = reg(ops, 1), rm = reg(ops, 2);
        uint32_t imm5 = 0;
        if (ops.size() == 4) {
            if (!isShiftOperand(ops[3])) operandFail(3, ops[3], tb ? "'asr n'" : "'lsl n'");
            Shift sh = parseShift(ops[3].expr, 0, false);
            if (sh.type != (tb ? 2u : 0u)) operandFail(3, ops[3], tb ? "'asr n'" : "'lsl n'");
            imm5 = sh.imm5;
        } else if (tb) {
            // PKHTB with no shift has no encoding of its own; it is PKHBT with Rn/Rm swapped.
            emit32(c | 0x06800010 | (rm << 16) | (rd << 12) | rn);
            return;
        }
        emit32(c | 0x06800010 | (tb ? 1u << 6 : 0) | (rn << 16) | (rd << 12) | (imm5 << 7) | rm);
    }

    void encodeMovWT(uint32_t c, uint32_t base, bool top, const std::vector<Operand> &ops) {
        uint32_t rd = reg(ops, 0);
        const Operand &op = ops[1];
        if (op.bracketed || plainReg(op) >= 0 || isShiftOperand(op)) operandFail(1, op, "a 16-bit immediate or a label");
        bool symbolic = false;
        std::function<void(const std::vector<Syllable> &)> scan = [&](const std::vector<Syllable> &syls) {
            for (const auto &s : syls) {
                if (s.kind == SylKind::Symbol && !equates_.count(s.text)) symbolic = true;
                if (s.kind == SylKind::Group) scan(s.group);
            }
        };
        scan(op.expr);
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t full = evalExpr(op.expr, &externalName, &needsBaseShift);
        uint32_t imm16;
        if (symbolic) {
            imm16 = top ? (full >> 16) & 0xFFFFu : full & 0xFFFFu;
            if (stage_ == 2 && allowExternal_) {
                uint16_t kind = top ? kArmRelocMovTHi : kArmRelocMovWLo;
                if (needsBaseShift) relocations_.push_back({offset_, "..", kind});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName, kind});
            }
        } else {
            if (full > 0xFFFF) rangeFail("'" + mn_ + "' immediate " + hexStr(full) + " is out of range 0..0xffff");
            imm16 = full & 0xFFFF;
        }
        emit32(c | base | ((imm16 >> 12) << 16) | (rd << 12) | (imm16 & 0xFFF));
    }

    // `b`/`bl`/`blx label`: imm24 = (target - (pc + 8)) / 4. A target in this object needs
    // no relocation; an external one gets a Rel24 the linker fills in.
    void encodeBranch(uint32_t bits, bool exchange, const std::vector<Operand> &ops) {
        const Operand &target = ops[0];
        if (target.bracketed || plainReg(target) >= 0 || isShiftOperand(target)) {
            operandFail(0, target, exchange ? "a register or a label" : "a label");
        }
        std::string externalName;
        uint32_t targetAddr = evalExpr(target.expr, &externalName);
        if (stage_ == 2 && allowExternal_ && !externalName.empty()) {
            relocations_.push_back({offset_, externalName, kArmRelocRel24});
            emit32(bits);
            return;
        }
        int64_t diff = static_cast<int64_t>(static_cast<int32_t>(targetAddr - (orgBase_ + offset_ + 8)));
        if (diff & 3) rangeFail("branch target '" + sylText(target.expr) + "' isn't word-aligned");
        int64_t rel = diff / 4;
        if (rel < -(1 << 23) || rel > (1 << 23) - 1) rangeFail("branch target '" + sylText(target.expr) + "' out of 24-bit range");
        emit32(bits | (static_cast<uint32_t>(rel) & 0x00FFFFFFu));
    }

    void encodeBlock(uint32_t c, uint32_t b, const std::vector<Operand> &ops) {
        if (ops.empty()) fail("'" + mn_ + "' takes '{wb} rn, registers...{, user}'");
        bool wb = false;
        uint32_t rn = baseWithWriteback(ops, 0, wb);
        size_t end = ops.size();
        bool user = end > 1 && plainWord(ops[end - 1]) == "user";
        if (user) end--;
        uint32_t list = regList(ops, 1, end);
        bool isLoad = (b & (1u << 20)) != 0;
        if (user && wb && !(isLoad && (list & 0x8000))) {
            fail("'" + mn_ + "' with 'user' can't write back unless it loads pc (exception return)");
        }
        emit32(c | b | (user ? 1u << 22 : 0) | (wb ? 1u << 21 : 0) | (rn << 16) | list);
    }

    uint32_t barrierOption(const Operand &op, const std::string &base) {
        static const std::unordered_map<std::string, uint32_t> names = {
            {"sy", 0xF},  {"st", 0xE},    {"ish", 0xB}, {"ishst", 0xA}, {"nsh", 0x7},
            {"nshst", 0x6}, {"un", 0x7}, {"unst", 0x6}, {"osh", 0x3},   {"oshst", 0x2},
        };
        std::string w = plainWord(op);
        if (!w.empty()) {
            auto it = names.find(w);
            if (it == names.end() || (base == "isb" && it->second != 0xF)) {
                fail("'" + w + "' isn't a valid '" + base + "' option");
            }
            return it->second;
        }
        if (op.bracketed) fail("'" + base + "' option must be a name or 0..15");
        uint32_t v = evalConst(op.expr);
        if (v > 15) rangeFail("'" + base + "' option " + std::to_string(v) + " is out of range 0..15");
        return v & 0xF;
    }

    void encodeMrs(uint32_t c, const std::vector<Operand> &ops) {
        count(ops, 2, 2, "rd, apsr|cpsr|spsr|banked register");
        uint32_t rd = reg(ops, 0);
        std::string src = plainWord(ops[1]);
        if (src == "apsr" || src == "cpsr") {
            emit32(c | 0x010F0000 | (rd << 12));
        } else if (src == "spsr") {
            emit32(c | 0x014F0000 | (rd << 12));
        } else if (auto it = bankedRegisters().find(src); it != bankedRegisters().end()) {
            emit32(c | 0x01000000 | bankedBits(it->second) | (rd << 12));
        } else {
            operandFail(1, ops[1], "apsr, cpsr, spsr or a banked register");
        }
    }

    void encodeMsr(uint32_t c, const std::vector<Operand> &ops) {
        count(ops, 2, 2, "fields, rn|imm");
        std::string dst = plainWord(ops[0]);
        if (auto it = bankedRegisters().find(dst); it != bankedRegisters().end()) {
            emit32(c | 0x0120F000 | bankedBits(it->second) | reg(ops, 1));
            return;
        }
        int64_t f = msrFields(dst);
        if (f < 0) operandFail(0, ops[0], "a status register with fields (apsr_nzcvq, cpsr_fc, spsr_fsxc, ...)");
        uint32_t fields = ((static_cast<uint32_t>(f) >> 4) << 22) | ((static_cast<uint32_t>(f) & 0xF) << 16);
        if (plainReg(ops[1]) >= 0) {
            emit32(c | 0x0120F000 | fields | reg(ops, 1));
        } else {
            emit32(c | 0x0320F000 | fields | modImm(imm(ops, 1)));
        }
    }

    void encodeCps(uint32_t b, const std::string &base, const std::vector<Operand> &ops) {
        if (base == "cps") {
            count(ops, 1, 1, "mode");
            emit32(b | (1u << 17) | immRange(ops, 0, 0, 31));
            return;
        }
        count(ops, 1, 2, "a|i|f flags{, mode}");
        std::string flags = plainWord(ops[0]);
        uint32_t bits = 0;
        for (char ch : flags) {
            uint32_t bit = ch == 'a' ? 0x100 : ch == 'i' ? 0x80 : ch == 'f' ? 0x40 : 0;
            if (bit == 0 || (bits & bit)) bits = 0x1000;
            bits |= bit;
        }
        if (flags.empty() || (bits & 0x1000)) operandFail(0, ops[0], "interrupt flags from 'a', 'i', 'f'");
        if (ops.size() == 2) bits |= (1u << 17) | immRange(ops, 1, 0, 31);
        emit32(b | bits);
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::string mn_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Builds the format-neutral ObjectFile from a completed object-mode
// Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kArmCoffMachine;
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
        obj.relocations.push_back({r.offset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label,
// isFunc) list the codegen's own debugSymbols_ collects.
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

std::string assembleArm(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleArmDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleArmObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
