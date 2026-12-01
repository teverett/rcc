#include "Arm64Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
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
#include "misc/Interval.h"

namespace rcc {

namespace {

// Carries the bare message so a caller can add source-line context before rethrowing.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("Arm64Assembler: " + m), msg(m) {}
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
    enum Kind { None, Equate, Org, Align, Dw, Db, Dh, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Align (1)/Dw/Db/Dh (N)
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

// A general-purpose register operand. Number 31 is either the zero register (`wzr`/`xzr`) or
// the stack pointer (`wsp`/`sp`), depending on the field it is encoded into.
struct GReg {
    int num = -1;
    bool wide = false;
    bool sp = false;
    bool zr = false;
};

bool gregName(const std::string &lower, GReg &r) {
    static const std::unordered_map<std::string, GReg> names = [] {
        std::unordered_map<std::string, GReg> m;
        for (int i = 0; i <= 30; i++) {
            m["w" + std::to_string(i)] = {i, false, false, false};
            m["x" + std::to_string(i)] = {i, true, false, false};
        }
        m["wzr"] = {31, false, false, true};
        m["xzr"] = {31, true, false, true};
        m["wsp"] = {31, false, true, false};
        m["sp"] = {31, true, true, false};
        m["fp"] = {29, true, false, false};
        m["lr"] = {30, true, false, false};
        return m;
    }();
    auto it = names.find(lower);
    if (it == names.end()) return false;
    r = it->second;
    return true;
}

// b0-b31, h0-h31, s0-s31, d0-d31, q0-q31, v0-v31.
bool isFpRegName(const std::string &lower) {
    if (lower.size() < 2 || lower.size() > 3 || std::string("bhsdqv").find(lower[0]) == std::string::npos) return false;
    for (size_t i = 1; i < lower.size(); i++) {
        if (!std::isdigit(static_cast<unsigned char>(lower[i]))) return false;
    }
    return std::atoi(lower.c_str() + 1) <= 31;
}

int condCode(const std::string &lower) {
    static const std::unordered_map<std::string, int> conds = {
        {"eq", 0}, {"ne", 1}, {"cs", 2},  {"hs", 2},  {"cc", 3},  {"lo", 3},  {"mi", 4},  {"pl", 5},  {"vs", 6},
        {"vc", 7}, {"hi", 8}, {"ls", 9}, {"ge", 10}, {"lt", 11}, {"gt", 12}, {"le", 13}, {"al", 14}, {"nv", 15},
    };
    auto it = conds.find(lower);
    return it == conds.end() ? -1 : it->second;
}

const char *const kCondList = "eq, ne, cs/hs, cc/lo, mi, pl, vs, vc, hi, ls, ge, lt, gt, le, al or nv";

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
    if (mnemonic == "org" || mnemonic == "align") {
        line.kind = mnemonic == "org" ? Line::Org : Line::Align;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("'" + mnemonic + "' needs one plain number operand");
        }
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
// ".." for a same-file address's base-shift.
struct Relocation {
    uint32_t offset;
    std::string symbolName;
    uint16_t kind;
};

// --- Bit-pattern helpers ----------------------------------------------------------

bool isMask(uint64_t v) { return v != 0 && ((v + 1) & v) == 0; }
bool isShiftedMask(uint64_t v) { return v != 0 && isMask((v - 1) | v); }
int countTrailingZeros(uint64_t v) {
    int n = 0;
    while (n < 64 && !(v & (1ull << n))) n++;
    return n;
}
int countTrailingOnes(uint64_t v) { return countTrailingZeros(~v); }
int countLeadingOnes(uint64_t v) {
    int n = 0;
    while (n < 64 && (v & (1ull << (63 - n)))) n++;
    return n;
}

// The N:immr:imms field of a logical (bitmask) immediate: a 2-, 4-, 8-, 16-, 32- or 64-bit
// element holding one contiguous run of ones, rotated, then replicated across the register.
// All-zeros and all-ones have no encoding.
bool encodeBitmask(uint64_t imm, int regSize, uint32_t &enc) {
    if (regSize == 32) {
        imm &= 0xFFFFFFFFull;
        imm |= imm << 32;
    }
    if (imm == 0 || imm == ~0ull) return false;
    int size = 64;
    do {
        size /= 2;
        uint64_t mask = (1ull << size) - 1;
        if ((imm & mask) != ((imm >> size) & mask)) {
            size *= 2;
            break;
        }
    } while (size > 2);
    uint64_t mask = ~0ull >> (64 - size);
    imm &= mask;
    int rot, ones;
    if (isShiftedMask(imm)) {
        rot = countTrailingZeros(imm);
        ones = countTrailingOnes(imm >> rot);
    } else {
        imm |= ~mask;
        if (!isShiftedMask(~imm)) return false;
        int leading = countLeadingOnes(imm);
        rot = 64 - leading;
        ones = leading + countTrailingOnes(imm) - (64 - size);
    }
    uint32_t immr = static_cast<uint32_t>((size - rot) & (size - 1));
    uint64_t nImms = ~static_cast<uint64_t>(size - 1) << 1;
    nImms |= static_cast<uint64_t>(ones - 1);
    uint32_t n = static_cast<uint32_t>(((nImms >> 6) & 1) ^ 1);
    enc = (n << 12) | (immr << 6) | static_cast<uint32_t>(nImms & 0x3F);
    return true;
}

std::string hexText(uint64_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

// Extend operators of the extended-register forms: option field value.
int extendOption(const std::string &kw) {
    static const std::unordered_map<std::string, int> ext = {
        {"uxtb", 0}, {"uxth", 1}, {"uxtw", 2}, {"uxtx", 3}, {"sxtb", 4}, {"sxth", 5}, {"sxtw", 6}, {"sxtx", 7},
    };
    auto it = ext.find(kw);
    return it == ext.end() ? -1 : it->second;
}

int shiftType(const std::string &kw) {
    if (kw == "lsl") return 0;
    if (kw == "lsr") return 1;
    if (kw == "asr") return 2;
    if (kw == "ror") return 3;
    return -1;
}

// A system register: op0, op1, CRn, CRm, op2, and which directions it allows.
struct SysReg {
    int op0, op1, crn, crm, op2;
    bool readable = true;
    bool writable = true;
};

const std::unordered_map<std::string, SysReg> &sysRegs() {
    static const std::unordered_map<std::string, SysReg> regs = [] {
        std::unordered_map<std::string, SysReg> m;
        auto rw = [&m](const char *n, int a, int b, int c, int d, int e) { m[n] = {a, b, c, d, e, true, true}; };
        auto ro = [&m](const char *n, int a, int b, int c, int d, int e) { m[n] = {a, b, c, d, e, true, false}; };
        auto wo = [&m](const char *n, int a, int b, int c, int d, int e) { m[n] = {a, b, c, d, e, false, true}; };
        rw("nzcv", 3, 3, 4, 2, 0);
        rw("daif", 3, 3, 4, 2, 1);
        rw("fpcr", 3, 3, 4, 4, 0);
        rw("fpsr", 3, 3, 4, 4, 1);
        rw("spsel", 3, 0, 4, 2, 0);
        ro("currentel", 3, 0, 4, 2, 2);
        rw("sp_el0", 3, 0, 4, 1, 0);
        rw("sp_el1", 3, 4, 4, 1, 0);
        rw("sp_el2", 3, 6, 4, 1, 0);
        rw("spsr_el1", 3, 0, 4, 0, 0);
        rw("elr_el1", 3, 0, 4, 0, 1);
        rw("spsr_el2", 3, 4, 4, 0, 0);
        rw("elr_el2", 3, 4, 4, 0, 1);
        rw("spsr_el3", 3, 6, 4, 0, 0);
        rw("elr_el3", 3, 6, 4, 0, 1);
        rw("tpidr_el0", 3, 3, 13, 0, 2);
        rw("tpidrro_el0", 3, 3, 13, 0, 3);
        rw("tpidr_el1", 3, 0, 13, 0, 4);
        rw("tpidr_el2", 3, 4, 13, 0, 2);
        rw("tpidr_el3", 3, 6, 13, 0, 2);
        rw("contextidr_el1", 3, 0, 13, 0, 1);
        rw("sctlr_el1", 3, 0, 1, 0, 0);
        rw("actlr_el1", 3, 0, 1, 0, 1);
        rw("cpacr_el1", 3, 0, 1, 0, 2);
        rw("sctlr_el2", 3, 4, 1, 0, 0);
        rw("hcr_el2", 3, 4, 1, 1, 0);
        rw("sctlr_el3", 3, 6, 1, 0, 0);
        rw("scr_el3", 3, 6, 1, 1, 0);
        rw("ttbr0_el1", 3, 0, 2, 0, 0);
        rw("ttbr1_el1", 3, 0, 2, 0, 1);
        rw("tcr_el1", 3, 0, 2, 0, 2);
        rw("ttbr0_el2", 3, 4, 2, 0, 0);
        rw("tcr_el2", 3, 4, 2, 0, 2);
        rw("vttbr_el2", 3, 4, 2, 1, 0);
        rw("ttbr0_el3", 3, 6, 2, 0, 0);
        rw("tcr_el3", 3, 6, 2, 0, 2);
        rw("esr_el1", 3, 0, 5, 2, 0);
        rw("esr_el2", 3, 4, 5, 2, 0);
        rw("esr_el3", 3, 6, 5, 2, 0);
        rw("far_el1", 3, 0, 6, 0, 0);
        rw("far_el2", 3, 4, 6, 0, 0);
        rw("far_el3", 3, 6, 6, 0, 0);
        rw("par_el1", 3, 0, 7, 4, 0);
        rw("mair_el1", 3, 0, 10, 2, 0);
        rw("mair_el2", 3, 4, 10, 2, 0);
        rw("mair_el3", 3, 6, 10, 2, 0);
        rw("vbar_el1", 3, 0, 12, 0, 0);
        rw("vbar_el2", 3, 4, 12, 0, 0);
        rw("vbar_el3", 3, 6, 12, 0, 0);
        ro("isr_el1", 3, 0, 12, 1, 0);
        ro("midr_el1", 3, 0, 0, 0, 0);
        ro("mpidr_el1", 3, 0, 0, 0, 5);
        ro("revidr_el1", 3, 0, 0, 0, 6);
        ro("id_aa64pfr0_el1", 3, 0, 0, 4, 0);
        ro("id_aa64dfr0_el1", 3, 0, 0, 5, 0);
        ro("id_aa64isar0_el1", 3, 0, 0, 6, 0);
        ro("id_aa64mmfr0_el1", 3, 0, 0, 7, 0);
        ro("ctr_el0", 3, 3, 0, 0, 1);
        ro("dczid_el0", 3, 3, 0, 0, 7);
        rw("cntfrq_el0", 3, 3, 14, 0, 0);
        ro("cntpct_el0", 3, 3, 14, 0, 1);
        ro("cntvct_el0", 3, 3, 14, 0, 2);
        rw("cntkctl_el1", 3, 0, 14, 1, 0);
        rw("cntp_tval_el0", 3, 3, 14, 2, 0);
        rw("cntp_ctl_el0", 3, 3, 14, 2, 1);
        rw("cntp_cval_el0", 3, 3, 14, 2, 2);
        rw("cntv_tval_el0", 3, 3, 14, 3, 0);
        rw("cntv_ctl_el0", 3, 3, 14, 3, 1);
        rw("cntv_cval_el0", 3, 3, 14, 3, 2);
        rw("cntvoff_el2", 3, 4, 14, 0, 3);
        rw("mdscr_el1", 2, 0, 0, 2, 2);
        wo("oslar_el1", 2, 0, 1, 0, 4);
        ro("oslsr_el1", 2, 0, 1, 1, 4);
        return m;
    }();
    return regs;
}

// `s<op0>_<op1>_c<n>_c<m>_<op2>`, the generic spelling of any system register.
bool genericSysReg(const std::string &lower, SysReg &r) {
    int v[5];
    char c1 = 0, c2 = 0;
    int consumed = 0;
    if (std::sscanf(lower.c_str(), "s%d_%d_%c%d_%c%d_%d%n", &v[0], &v[1], &c1, &v[2], &c2, &v[3], &v[4], &consumed) != 7 ||
        static_cast<size_t>(consumed) != lower.size() || c1 != 'c' || c2 != 'c') {
        return false;
    }
    if (v[0] < 2 || v[0] > 3 || v[1] < 0 || v[1] > 7 || v[2] < 0 || v[2] > 15 || v[3] < 0 || v[3] > 15 || v[4] < 0 ||
        v[4] > 7) {
        return false;
    }
    r = {v[0], v[1], v[2], v[3], v[4], true, true};
    return true;
}

// `ic`/`dc`/`at`/`tlbi` operations: the SYS op1, CRn, CRm, op2 they stand for, and whether
// they take an Xt operand.
struct SysOp {
    int op1, crn, crm, op2;
    bool needsRt;
};

const std::unordered_map<std::string, std::unordered_map<std::string, SysOp>> &sysAliases() {
    static const std::unordered_map<std::string, std::unordered_map<std::string, SysOp>> table = {
        {"ic", {{"ialluis", {0, 7, 1, 0, false}}, {"iallu", {0, 7, 5, 0, false}}, {"ivau", {3, 7, 5, 1, true}}}},
        {"dc",
         {{"zva", {3, 7, 4, 1, true}},
          {"ivac", {0, 7, 6, 1, true}},
          {"isw", {0, 7, 6, 2, true}},
          {"cvac", {3, 7, 10, 1, true}},
          {"csw", {0, 7, 10, 2, true}},
          {"cvau", {3, 7, 11, 1, true}},
          {"civac", {3, 7, 14, 1, true}},
          {"cisw", {0, 7, 14, 2, true}}}},
        {"at",
         {{"s1e1r", {0, 7, 8, 0, true}},
          {"s1e1w", {0, 7, 8, 1, true}},
          {"s1e0r", {0, 7, 8, 2, true}},
          {"s1e0w", {0, 7, 8, 3, true}},
          {"s1e2r", {4, 7, 8, 0, true}},
          {"s1e2w", {4, 7, 8, 1, true}},
          {"s1e3r", {6, 7, 8, 0, true}},
          {"s1e3w", {6, 7, 8, 1, true}}}},
        {"tlbi",
         {{"vmalle1is", {0, 8, 3, 0, false}},
          {"vae1is", {0, 8, 3, 1, true}},
          {"aside1is", {0, 8, 3, 2, true}},
          {"vaae1is", {0, 8, 3, 3, true}},
          {"vale1is", {0, 8, 3, 5, true}},
          {"vaale1is", {0, 8, 3, 7, true}},
          {"vmalle1", {0, 8, 7, 0, false}},
          {"vae1", {0, 8, 7, 1, true}},
          {"aside1", {0, 8, 7, 2, true}},
          {"vaae1", {0, 8, 7, 3, true}},
          {"vale1", {0, 8, 7, 5, true}},
          {"vaale1", {0, 8, 7, 7, true}},
          {"alle2", {4, 8, 7, 0, false}},
          {"alle1", {4, 8, 7, 4, false}},
          {"alle2is", {4, 8, 3, 0, false}},
          {"alle1is", {4, 8, 3, 4, false}},
          {"vae2", {4, 8, 7, 1, true}},
          {"alle3", {6, 8, 7, 0, false}},
          {"alle3is", {6, 8, 3, 0, false}},
          {"vae3", {6, 8, 7, 1, true}}}},
    };
    return table;
}

int barrierOption(const std::string &lower) {
    static const std::unordered_map<std::string, int> opts = {
        {"oshld", 1}, {"oshst", 2}, {"osh", 3}, {"nshld", 5}, {"nshst", 6}, {"nsh", 7},
        {"ishld", 9}, {"ishst", 10}, {"ish", 11}, {"ld", 13},  {"st", 14},    {"sy", 15},
    };
    auto it = opts.find(lower);
    return it == opts.end() ? -1 : it->second;
}

// PRFM's <prfop>: type (pld/pli/pst), target (l1/l2/l3) and policy (keep/strm).
int prefetchOp(const std::string &lower) {
    if (lower.size() != 9) return -1;
    std::string type = lower.substr(0, 3), target = lower.substr(3, 2), policy = lower.substr(5);
    int t = type == "pld" ? 0 : type == "pli" ? 1 : type == "pst" ? 2 : -1;
    int l = target == "l1" ? 0 : target == "l2" ? 1 : target == "l3" ? 2 : -1;
    int p = policy == "keep" ? 0 : policy == "strm" ? 1 : -1;
    if (t < 0 || l < 0 || p < 0) return -1;
    return (t << 3) | (l << 1) | p;
}

// ARMv8.1 Large System Extension atomics: CAS, CASP, SWP, LD<op>, ST<op>, with any of the
// acquire/release and byte/halfword suffixes.
bool isLseAtomic(const std::string &m) {
    static const char *const bases[] = {"casp", "cas", "swp", "ldadd", "ldclr", "ldeor", "ldset", "ldsmax", "ldsmin",
                                        "ldumax", "ldumin", "stadd", "stclr", "steor", "stset", "stsmax", "stsmin",
                                        "stumax", "stumin"};
    for (const char *b : bases) {
        std::string base = b;
        if (m.compare(0, base.size(), base) != 0) continue;
        std::string rest = m.substr(base.size());
        for (const char *order : {"", "a", "l", "al"}) {
            for (const char *size : {"", "b", "h"}) {
                if (rest == std::string(order) + size) return true;
            }
        }
    }
    return false;
}

bool isFpSimdMnemonic(const std::string &m) {
    static const std::unordered_set<std::string> names = {
        "fmov",   "fadd",   "fsub",   "fmul",   "fdiv",   "fnmul",  "fmadd",  "fmsub",  "fnmadd", "fnmsub",
        "fabs",   "fneg",   "fsqrt",  "fcmp",   "fcmpe",  "fccmp",  "fccmpe", "fcsel",  "fcvt",   "fcvtzs",
        "fcvtzu", "fcvtas", "fcvtau", "fcvtns", "fcvtnu", "fcvtps", "fcvtpu", "fcvtms", "fcvtmu", "frinta",
        "frinti", "frintm", "frintn", "frintp", "frintx", "frintz", "fmax",   "fmin",   "fmaxnm", "fminnm",
        "scvtf",  "ucvtf",  "dup",    "ins",    "umov",   "smov",   "movi",   "mvni",   "ld1",    "ld2",
        "ld3",    "ld4",    "st1",    "st2",    "st3",    "st4",    "ld1r",   "ld2r",   "ld3r",   "ld4r",
        "ext",    "tbl",    "tbx",    "zip1",   "zip2",   "uzp1",   "uzp2",   "trn1",   "trn2",   "xtn",
        "addp",   "addv",   "aese",   "aesd",   "aesmc",  "aesimc", "sha1c",  "sha256h",
    };
    return names.count(m) > 0;
}

bool isAarch32Mnemonic(const std::string &m) {
    static const std::unordered_set<std::string> names = {
        "push", "pop",  "ldm",  "stm",  "ldmia", "stmdb", "ldmfd", "stmfd", "bx",   "blx",   "movw",  "movt",
        "mla",  "mls",  "rsb",  "rsc",  "teq",   "swi",   "ldrd",  "strd",  "ldrex", "strex", "it",    "cpsid",
        "cpsie", "umlal", "smlal", "mrc", "mcr",   "ldrexd", "strexd",
    };
    return names.count(m) > 0;
}

// --- Two-pass assembly ----------------------------------------------------
class Assembler {
   public:
    explicit Assembler(bool allowExternal, bool darwinHosted = false)
        : allowExternal_(allowExternal), darwinHosted_(darwinHosted) {}

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint64_t orgBase() const { return orgBase_; }
    const std::unordered_map<std::string, uint64_t> &labels() const { return labels_; }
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
                labels_[line.equateName] = evalExpr(line.exprList.at(0)).value;
                equates_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0)).value;
                return;
            case Line::Align: {
                uint64_t n = evalExpr(line.exprList.at(0)).value;
                if (n == 0) fail("'align' operand must be nonzero");
                while ((orgBase_ + offset_) % n != 0) emit8(0);
                return;
            }
            case Line::Dw:
                for (const auto &e : line.exprList) emit32(static_cast<uint32_t>(evalExpr(e).value));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(evalExpr(e).value));
                return;
            case Line::Dh:
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(evalExpr(e).value));
                return;
            case Line::Instr:
                mn_ = line.mnemonic;
                ops_ = &line.operands;
                encodeInstr();
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({static_cast<uint32_t>(orgBase_ + offset_), line.debugLine});
                return;
        }
    }

    // --- expression evaluation ---------------------------------------------
    struct Value {
        uint64_t value = 0;
        std::string external;       // an undefined symbol, deferred to the linker (object mode)
        bool localAddress = false;  // refers to a label of this object (object mode)
        bool label = false;         // refers to any label rather than only numbers and equates
    };

    Value evalExpr(const std::vector<Syllable> &syls) {
        Value out;
        for (const auto &syl : syls) {
            uint64_t v = resolveSyllable(syl, out);
            out.value = syl.sign == '-' ? out.value - v : out.value + v;
        }
        return out;
    }

    uint64_t resolveSyllable(const Syllable &syl, Value &out) {
        if (syl.kind == SylKind::Group) {
            Value inner = evalExpr(syl.group);
            if (!inner.external.empty()) out.external = inner.external;
            out.localAddress = out.localAddress || inner.localAddress;
            out.label = out.label || inner.label;
            return inner.value;
        }
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            try {
                if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) return std::stoull(t.substr(2), nullptr, 16);
                return std::stoull(t);
            } catch (const std::out_of_range &) {
                fail("number '" + t + "' doesn't fit in 64 bits");
            }
        }
        std::string lower = toLower(syl.text);
        GReg r;
        if (gregName(lower, r) || isFpRegName(lower)) fail("register '" + syl.text + "' can't be used as a value here");
        auto it = labels_.find(syl.text);
        bool equate = equates_.count(syl.text) > 0;
        if (!equate) out.label = true;
        if (it != labels_.end()) {
            if (allowExternal_ && !equate) out.localAddress = true;
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_) {
                out.external = syl.text;
                return 0;
            }
            fail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    // Range and encodability failures depend on label values, which are only final in the
    // second pass.
    void rangeFail(const std::string &msg) {
        if (stage_ == 2) fail(msg);
    }

    // --- emission --------------------------------------------------------------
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
    uint64_t pc() const { return orgBase_ + offset_; }

    // --- operand helpers ---------------------------------------------------
    const Operand &op(size_t i) const { return (*ops_)[i]; }
    size_t count() const { return ops_->size(); }

    [[noreturn]] void operandFail(size_t i, const std::string &what) {
        fail("'" + mn_ + "' operand " + std::to_string(i + 1) + " must be " + what + ", not '" + opText(op(i)) + "'");
    }

    void arity(size_t lo, size_t hi, const std::string &syntax) {
        if (count() < lo || count() > hi) fail("'" + mn_ + "' takes '" + syntax + "'");
    }

    static bool singleSymbol(const Operand &o, std::string &lower) {
        if (o.bracketed || o.expr.size() != 1 || o.expr[0].sign != 0 || o.expr[0].kind != SylKind::Symbol) return false;
        lower = toLower(o.expr[0].text);
        return true;
    }

    bool isReg(size_t i) const {
        std::string lower;
        GReg r;
        return i < count() && singleSymbol(op(i), lower) && gregName(lower, r);
    }

    static std::string regDesc(int width, bool spField) {
        if (width == 1) return spField ? "a 64-bit register (x0-x30 or sp)" : "a 64-bit register (x0-x30 or xzr)";
        if (width == 0) return spField ? "a 32-bit register (w0-w30 or wsp)" : "a 32-bit register (w0-w30 or wzr)";
        return spField ? "a register (x0-x30, w0-w30, sp or wsp)" : "a register (x0-x30, w0-w30, xzr or wzr)";
    }

    // Any general register of width `width` (0 = W, 1 = X, -1 = either), sp or zero register
    // included; checkField() narrows that down once the encoding is known.
    GReg regAny(size_t i, int width, bool spField = false) {
        std::string lower;
        GReg r;
        if (!singleSymbol(op(i), lower) || !gregName(lower, r)) {
            if (singleSymbol(op(i), lower) && isFpRegName(lower)) {
                fail("floating-point/SIMD register '" + op(i).expr[0].text + "' isn't supported on this target");
            }
            operandFail(i, regDesc(width, spField));
        }
        if (width >= 0 && r.wide != (width == 1)) operandFail(i, regDesc(width, spField));
        return r;
    }

    // Number 31 in this field means sp (`spField`) or the zero register.
    void checkField(size_t i, const GReg &r, bool spField) {
        if ((spField && r.zr) || (!spField && r.sp)) operandFail(i, regDesc(r.wide ? 1 : 0, spField));
    }

    GReg reg(size_t i, int width, bool spField = false) {
        GReg r = regAny(i, width, spField);
        checkField(i, r, spField);
        return r;
    }

    // A plain value operand (not a register, not bracketed).
    Value value(size_t i, const std::string &what) {
        const Operand &o = op(i);
        std::string lower;
        if (o.bracketed) operandFail(i, what);
        GReg r;
        if (singleSymbol(o, lower) && (gregName(lower, r) || isFpRegName(lower))) operandFail(i, what);
        return evalExpr(o.expr);
    }

    // An absolute value that no relocation can patch.
    int64_t constant(size_t i, const std::string &what) {
        Value v = value(i, what);
        if (stage_ == 2 && (!v.external.empty() || v.localAddress)) {
            fail("'" + opText(op(i)) + "' is an address that needs a relocation '" + mn_ + "' can't carry");
        }
        return static_cast<int64_t>(v.value);
    }

    int64_t constantIn(size_t i, int64_t lo, int64_t hi, const std::string &what) {
        int64_t v = constant(i, what);
        if (v < lo || v > hi) {
            rangeFail("'" + mn_ + "' " + what + " " + std::to_string(v) + " is out of range " + std::to_string(lo) +
                      ".." + std::to_string(hi));
        }
        return v;
    }

    // A modifier operand such as `lsl 12`, `uxtw 2` or `sxtb`: a keyword, then an optional amount.
    struct Modifier {
        std::string keyword;
        bool hasAmount = false;
        int64_t amount = 0;
    };

    bool modifierAt(size_t i, Modifier &m) { return !op(i).bracketed && modifierFrom(op(i).expr, m); }

    bool modifierFrom(const std::vector<Syllable> &expr, Modifier &m) {
        if (expr.empty() || expr[0].sign != 0 || expr[0].kind != SylKind::Symbol) return false;
        std::string kw = toLower(expr[0].text);
        if (shiftType(kw) < 0 && extendOption(kw) < 0) return false;
        m.keyword = kw;
        if (expr.size() > 1) {
            std::vector<Syllable> rest(expr.begin() + 1, expr.end());
            Value v = evalExpr(rest);
            if (stage_ == 2 && (!v.external.empty() || v.localAddress)) fail("shift amount must be a constant");
            m.hasAmount = true;
            m.amount = static_cast<int64_t>(v.value);
        }
        return true;
    }

    int cond(size_t i, bool allowAlNv) {
        std::string lower;
        int c = singleSymbol(op(i), lower) ? condCode(lower) : -1;
        if (c < 0) operandFail(i, std::string("a condition (") + kCondList + ")");
        if (!allowAlNv && c >= 14) fail("'" + mn_ + "' can't take condition '" + lower + "'");
        return c;
    }

    // A PC-relative label operand: returns target - this instruction's address, in bytes.
    // `external` (when non-null) receives an undefined symbol in object mode, else that is an
    // error.
    int64_t pcRelative(size_t i, std::string *external = nullptr) {
        const Operand &o = op(i);
        if (o.bracketed || isReg(i)) operandFail(i, "a label");
        Value v = evalExpr(o.expr);
        if (stage_ == 2 && !v.external.empty()) {
            if (external) {
                *external = v.external;
                return 0;
            }
            fail("PC-relative reference to external symbol '" + v.external + "' isn't supported");
        }
        return static_cast<int64_t>(v.value - pc());
    }

    // A branch offset in words, checked against a signed `bits`-wide field.
    uint32_t branchField(size_t i, int bits, std::string *external = nullptr) {
        int64_t rel = pcRelative(i, external);
        if (rel % 4 != 0) rangeFail("branch target '" + opText(op(i)) + "' isn't word-aligned");
        int64_t words = rel / 4;
        int64_t limit = int64_t{1} << (bits - 1);
        if (words < -limit || words >= limit) {
            rangeFail("branch target '" + opText(op(i)) + "' is out of " + std::to_string(bits) + "-bit range (" +
                      std::to_string(rel) + " bytes)");
        }
        return static_cast<uint32_t>(words) & ((1u << bits) - 1);
    }

    // `[xn]`, `[xn+imm]`, `[xn-imm]`, `[xn+rm {extend {amount}}]`, with an optional `wb` prefix
    // (pre-index writeback).
    struct Mem {
        GReg base;
        bool writeback = false;
        bool regOffset = false;
        bool hasOffset = false;
        int64_t offset = 0;
        GReg index;
        Modifier mod;
        bool hasMod = false;
    };

    Mem mem(size_t i) {
        const Operand &o = op(i);
        if (!o.bracketed) operandFail(i, "an address '[xn...]'");
        Mem m;
        if (!o.prefix.empty()) {
            if (o.prefix != "wb") fail("unknown address prefix '" + o.prefix + "' (only 'wb' is defined)");
            m.writeback = true;
        }
        const auto &syls = o.expr;
        if (syls[0].sign != 0 || syls[0].kind != SylKind::Symbol || !gregName(toLower(syls[0].text), m.base)) {
            fail("address '" + opText(o) + "' must start with a base register");
        }
        if (!m.base.wide || m.base.zr) fail("base register in '" + opText(o) + "' must be a 64-bit register or sp");
        if (syls.size() == 1) return m;
        if (syls[1].sign == 0) fail("expected '+' or '-' after the base register in '" + opText(o) + "'");
        if (syls[1].kind == SylKind::Symbol && gregName(toLower(syls[1].text), m.index)) {
            if (syls[1].sign != '+') fail("a register offset can't be subtracted in '" + opText(o) + "'");
            if (m.writeback) fail("a register offset can't be written back in '" + opText(o) + "'");
            if (m.index.sp) fail("index register in '" + opText(o) + "' can't be sp");
            m.regOffset = true;
            if (syls.size() > 2) {
                if (!modifierFrom(std::vector<Syllable>(syls.begin() + 2, syls.end()), m.mod)) fail("expected lsl, uxtw, sxtw or sxtx after the index register in '" + opText(o) + "'");
                m.hasMod = true;
            }
            return m;
        }
        std::vector<Syllable> rest(syls.begin() + 1, syls.end());
        Value v = evalExpr(rest);
        if (stage_ == 2 && (!v.external.empty() || v.localAddress)) {
            fail("offset in '" + opText(o) + "' is an address that needs a relocation");
        }
        m.hasOffset = true;
        m.offset = static_cast<int64_t>(v.value);
        return m;
    }

    // --- encoders ------------------------------------------------------------
    static uint32_t sfBit(bool wide) { return wide ? 0x80000000u : 0u; }
    static uint32_t field(int v, int shift) { return static_cast<uint32_t>(v) << shift; }

    void addSubImm(bool wide, bool sub, bool setFlags, int sh, uint32_t imm12, int rn, int rd) {
        emit32(sfBit(wide) | (sub ? 0x40000000u : 0u) | (setFlags ? 0x20000000u : 0u) | 0x11000000u | field(sh, 22) |
               ((imm12 & 0xFFFu) << 10) | field(rn, 5) | static_cast<uint32_t>(rd));
    }

    // add/adds/sub/subs/cmp/cmn: immediate, shifted-register and extended-register forms.
    void encAddSub(bool sub, bool setFlags, bool hasRd) {
        size_t n0 = hasRd ? 1 : 0;
        arity(n0 + 2, n0 + 3,
              std::string(hasRd ? "rd, " : "") + "rn, rm{, shift amount} | rn, rm, extend {amount} | rn, imm{, lsl 12}");
        GReg rd{31, false, false, true};
        int width;
        if (hasRd) {
            rd = regAny(0, -1);
            width = rd.wide ? 1 : 0;
        } else {
            width = regAny(0, -1).wide ? 1 : 0;
        }
        GReg rn = regAny(n0, width);
        bool wide = width == 1;
        rd.wide = wide;
        if (isReg(n0 + 1)) {
            GReg rm = regAny(n0 + 1, -1);
            Modifier mod;
            bool hasMod = count() > n0 + 2;
            if (hasMod && !modifierAt(n0 + 2, mod)) operandFail(n0 + 2, "a shift (lsl, lsr, asr) or an extend (uxtb-sxtx)");
            bool extended = extendOption(mod.keyword) >= 0 || ((mod.keyword.empty() || mod.keyword == "lsl") &&
                                                               ((hasRd && !setFlags && rd.sp) || rn.sp));
            if (extended) {
                if (hasRd) checkField(0, rd, !setFlags);
                checkField(n0, rn, true);
                int option = extendOption(mod.keyword);
                if (option < 0) option = wide ? 3 : 2;
                int rmWidth = (wide && (option == 3 || option == 7)) ? 1 : 0;
                if (rm.wide != (rmWidth == 1)) operandFail(n0 + 1, regDesc(rmWidth, false));
                checkField(n0 + 1, rm, false);
                int64_t amount = mod.amount;
                if (amount < 0 || amount > 4) rangeFail("'" + mn_ + "' extend amount " + std::to_string(amount) + " is out of range 0..4");
                emit32(sfBit(wide) | (sub ? 0x40000000u : 0u) | (setFlags ? 0x20000000u : 0u) | 0x0B200000u |
                       field(rm.num, 16) | field(option, 13) | field(static_cast<int>(amount & 7), 10) | field(rn.num, 5) |
                       static_cast<uint32_t>(rd.num));
                return;
            }
            if (hasRd) checkField(0, rd, false);
            checkField(n0, rn, false);
            if (rm.wide != wide) operandFail(n0 + 1, regDesc(width, false));
            checkField(n0 + 1, rm, false);
            int type = mod.keyword.empty() ? 0 : shiftType(mod.keyword);
            if (type == 3) operandFail(n0 + 2, "a shift (lsl, lsr or asr)");
            if (hasMod && !mod.hasAmount) fail("'" + mod.keyword + "' needs a shift amount");
            int64_t maxShift = wide ? 63 : 31;
            if (mod.amount < 0 || mod.amount > maxShift) {
                rangeFail("'" + mn_ + "' shift amount " + std::to_string(mod.amount) + " is out of range 0.." + std::to_string(maxShift));
            }
            emit32(sfBit(wide) | (sub ? 0x40000000u : 0u) | (setFlags ? 0x20000000u : 0u) | 0x0B000000u |
                   field(type, 22) | field(rm.num, 16) | field(static_cast<int>(mod.amount & 63), 10) | field(rn.num, 5) |
                   static_cast<uint32_t>(rd.num));
            return;
        }
        if (hasRd) checkField(0, rd, !setFlags);
        checkField(n0, rn, true);
        int64_t v = constant(n0 + 1, "immediate");
        bool explicitShift = count() > n0 + 2;
        int sh = 0;
        if (explicitShift) {
            Modifier mod;
            if (!modifierAt(n0 + 2, mod) || mod.keyword != "lsl" || !mod.hasAmount || (mod.amount != 0 && mod.amount != 12)) {
                operandFail(n0 + 2, "'lsl 0' or 'lsl 12'");
            }
            sh = mod.amount == 12 ? 1 : 0;
            if (v < 0 || v > 4095) rangeFail("'" + mn_ + "' immediate " + std::to_string(v) + " is out of range 0..4095");
        } else {
            if (v < 0 && v != INT64_MIN) {
                sub = !sub;
                v = -v;
            }
            if (v > 4095) {
                if ((v & 0xFFF) == 0 && (v >> 12) <= 4095) {
                    sh = 1;
                    v >>= 12;
                } else {
                    rangeFail("'" + mn_ + "' immediate " + std::to_string(v) +
                              " is out of range 0..4095 (optionally shifted left by 12)");
                }
            }
        }
        addSubImm(wide, sub, setFlags, sh, static_cast<uint32_t>(v), rn.num, rd.num);
    }

    // neg/negs rd, rm{, shift amount}: sub(s) rd, zr, rm.
    void encNeg(bool setFlags) {
        arity(2, 3, "rd, rm{, shift amount}");
        GReg rd = reg(0, -1);
        GReg rm = reg(1, rd.wide ? 1 : 0);
        Modifier mod;
        if (count() == 3 && !modifierAt(2, mod)) operandFail(2, "a shift (lsl, lsr or asr)");
        int type = mod.keyword.empty() ? 0 : shiftType(mod.keyword);
        if (type < 0 || type == 3) operandFail(2, "a shift (lsl, lsr or asr)");
        if (count() == 3 && !mod.hasAmount) fail("'" + mod.keyword + "' needs a shift amount");
        int64_t maxShift = rd.wide ? 63 : 31;
        if (mod.amount < 0 || mod.amount > maxShift) {
            rangeFail("'" + mn_ + "' shift amount " + std::to_string(mod.amount) + " is out of range 0.." + std::to_string(maxShift));
        }
        emit32(sfBit(rd.wide) | 0x40000000u | (setFlags ? 0x20000000u : 0u) | 0x0B000000u | field(type, 22) |
               field(rm.num, 16) | field(static_cast<int>(mod.amount & 63), 10) | field(31, 5) | static_cast<uint32_t>(rd.num));
    }

    // adc/adcs/sbc/sbcs rd, rn, rm; ngc/ngcs rd, rm.
    void encAddSubCarry(bool sub, bool setFlags, bool negate) {
        if (negate) {
            arity(2, 2, "rd, rm");
        } else {
            arity(3, 3, "rd, rn, rm");
        }
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        int rn = negate ? 31 : reg(1, w).num;
        GReg rm = reg(negate ? 1 : 2, w);
        emit32(sfBit(rd.wide) | (sub ? 0x40000000u : 0u) | (setFlags ? 0x20000000u : 0u) | 0x1A000000u |
               field(rm.num, 16) | field(rn, 5) | static_cast<uint32_t>(rd.num));
    }

    // A logical immediate for a `wide` or 32-bit register: the N:immr:imms field.
    uint32_t bitmaskField(size_t i, bool wide, bool invert = false) {
        int64_t v = constant(i, "an immediate");
        uint64_t u = static_cast<uint64_t>(v);
        if (!wide) {
            if ((v >> 32) != 0 && (v >> 31) != -1) {
                rangeFail("'" + mn_ + "' immediate " + hexText(u) + " doesn't fit in 32 bits");
            }
            u &= 0xFFFFFFFFull;
        }
        if (invert) u = wide ? ~u : (~u & 0xFFFFFFFFull);
        uint32_t enc = 0;
        if (!encodeBitmask(u, wide ? 64 : 32, enc)) {
            rangeFail("'" + mn_ + "' immediate " + hexText(static_cast<uint64_t>(v) & (wide ? ~0ull : 0xFFFFFFFFull)) +
                      " can't be encoded as a logical (bitmask) immediate");
        }
        return enc;
    }

    void emitLogicalReg(bool wide, uint32_t opc, bool n, int type, int amount, int rm, int rn, int rd) {
        emit32(sfBit(wide) | (opc << 29) | 0x0A000000u | field(type, 22) | (n ? 0x00200000u : 0u) | field(rm, 16) |
               field(amount & 63, 10) | field(rn, 5) | static_cast<uint32_t>(rd));
    }

    void logicalShift(size_t i, bool wide, int &type, int &amount) {
        type = 0;
        amount = 0;
        if (count() <= i) return;
        Modifier mod;
        if (!modifierAt(i, mod) || shiftType(mod.keyword) < 0) operandFail(i, "a shift (lsl, lsr, asr or ror)");
        if (!mod.hasAmount) fail("'" + mod.keyword + "' needs a shift amount");
        type = shiftType(mod.keyword);
        int64_t maxShift = wide ? 63 : 31;
        if (mod.amount < 0 || mod.amount > maxShift) {
            rangeFail("'" + mn_ + "' shift amount " + std::to_string(mod.amount) + " is out of range 0.." + std::to_string(maxShift));
        }
        amount = static_cast<int>(mod.amount & 63);
    }

    // and/orr/eor/ands (immediate or shifted register), bic/orn/eon/bics (register), tst.
    void encLogical(uint32_t opc, bool n, bool hasRd, bool immAllowed) {
        size_t n0 = hasRd ? 1 : 0;
        arity(n0 + 2, n0 + 3, std::string(hasRd ? "rd, " : "") + "rn, rm{, shift amount}" + (immAllowed ? " | rn, imm" : ""));
        GReg rd{31, false, false, true};
        int width = regAny(0, -1).wide ? 1 : 0;
        if (hasRd) rd = regAny(0, width);
        GReg rn = reg(n0, width);
        bool wide = width == 1;
        if (!isReg(n0 + 1)) {
            if (!immAllowed) operandFail(n0 + 1, regDesc(width, false) + " ('" + mn_ + "' has no immediate form)");
            if (count() > n0 + 2) fail("'" + mn_ + "' immediate can't be shifted");
            if (hasRd) checkField(0, rd, opc != 3);
            uint32_t enc = bitmaskField(n0 + 1, wide);
            emit32(sfBit(wide) | (opc << 29) | 0x12000000u | (enc << 10) | field(rn.num, 5) | static_cast<uint32_t>(rd.num));
            return;
        }
        if (hasRd) checkField(0, rd, false);
        GReg rm = reg(n0 + 1, width);
        int type, amount;
        logicalShift(n0 + 2, wide, type, amount);
        emitLogicalReg(wide, opc, n, type, amount, rm.num, rn.num, rd.num);
    }

    // mvn rd, rm{, shift amount}: orn rd, zr, rm.
    void encMvn() {
        arity(2, 3, "rd, rm{, shift amount}");
        GReg rd = reg(0, -1);
        GReg rm = reg(1, rd.wide ? 1 : 0);
        int type, amount;
        logicalShift(2, rd.wide, type, amount);
        emitLogicalReg(rd.wide, 1, true, type, amount, rm.num, 31, rd.num);
    }

    void emitMovWide(bool wide, uint32_t opc, int hw, uint32_t imm16, int rd) {
        emit32(sfBit(wide) | (opc << 29) | 0x12800000u | field(hw, 21) | ((imm16 & 0xFFFFu) << 5) | static_cast<uint32_t>(rd));
    }

    // movz/movn/movk rd, imm16{, lsl 0|16|32|48}. A label operand stands for the 16-bit chunk of
    // its address the shift selects.
    void encMovWide(uint32_t opc) {
        arity(2, 3, "rd, imm16{, lsl 0|16|32|48}");
        GReg rd = reg(0, -1);
        int shift = 0;
        if (count() == 3) {
            Modifier mod;
            if (!modifierAt(2, mod) || mod.keyword != "lsl" || !mod.hasAmount) operandFail(2, "'lsl 0', 'lsl 16', 'lsl 32' or 'lsl 48'");
            if (mod.amount != 0 && mod.amount != 16 && !(rd.wide && (mod.amount == 32 || mod.amount == 48))) {
                rangeFail("'" + mn_ + "' shift must be " + std::string(rd.wide ? "0, 16, 32 or 48" : "0 or 16") +
                          ", not " + std::to_string(mod.amount));
            }
            shift = static_cast<int>(mod.amount & 48);
        }
        Value v = value(1, "an immediate or label");
        uint32_t imm16;
        if (v.label) {
            if (opc == 0) fail("'movn' can't take a label operand");
            imm16 = static_cast<uint32_t>((v.value >> shift) & 0xFFFFu);
            if (stage_ == 2 && (v.localAddress || !v.external.empty())) {
                uint16_t kind;
                if (opc == 2 && shift == 0) {
                    kind = kArm64RelocMovZLo;
                } else if (opc == 3 && shift == 16) {
                    kind = kArm64RelocMovKHi;
                } else {
                    fail("'" + mn_ + "' with a label and 'lsl " + std::to_string(shift) +
                         "' needs a relocation that only 'movz rd, label' and 'movk rd, label, lsl 16' carry");
                }
                if (v.localAddress) relocations_.push_back({static_cast<uint32_t>(offset_), "..", kind});
                if (!v.external.empty()) relocations_.push_back({static_cast<uint32_t>(offset_), v.external, kind});
            }
        } else {
            int64_t n = static_cast<int64_t>(v.value);
            if (n < 0 || n > 0xFFFF) rangeFail("'" + mn_ + "' immediate " + std::to_string(n) + " is out of range 0..65535");
            imm16 = static_cast<uint32_t>(n) & 0xFFFFu;
        }
        emitMovWide(rd.wide, opc, shift / 16, imm16, rd.num);
    }

    // mov rd, rm | mov rd|sp, sp|rn | mov rd, imm (as movz, movn or a bitmask orr).
    void encMov() {
        arity(2, 2, "rd, rm | rd, imm");
        GReg rd = regAny(0, -1);
        int width = rd.wide ? 1 : 0;
        if (isReg(1)) {
            GReg rm = regAny(1, width);
            if (rd.sp || rm.sp) {
                checkField(0, rd, true);
                checkField(1, rm, true);
                addSubImm(rd.wide, false, false, 0, 0, rm.num, rd.num);
                return;
            }
            emitLogicalReg(rd.wide, 1, false, 0, 0, rm.num, 31, rd.num);
            return;
        }
        int64_t v = constant(1, "a register or immediate");
        uint64_t u = static_cast<uint64_t>(v);
        if (!rd.wide) {
            if ((v >> 32) != 0 && (v >> 31) != -1) rangeFail("'mov' immediate " + hexText(u) + " doesn't fit in 32 bits");
            u &= 0xFFFFFFFFull;
        }
        int chunks = rd.wide ? 4 : 2;
        uint64_t mask = rd.wide ? ~0ull : 0xFFFFFFFFull;
        if (!rd.sp) {
            for (int hw = 0; hw < chunks; hw++) {
                if ((u & ~(0xFFFFull << (16 * hw))) == 0 && (u != 0 || hw == 0)) {
                    emitMovWide(rd.wide, 2, hw, static_cast<uint32_t>(u >> (16 * hw)), rd.num);
                    return;
                }
            }
            uint64_t inv = ~u & mask;
            for (int hw = 0; hw < chunks; hw++) {
                if ((inv & ~(0xFFFFull << (16 * hw))) == 0 && (inv != 0 || hw == 0)) {
                    emitMovWide(rd.wide, 0, hw, static_cast<uint32_t>(inv >> (16 * hw)), rd.num);
                    return;
                }
            }
        }
        uint32_t enc = 0;
        if (!rd.zr && encodeBitmask(u, rd.wide ? 64 : 32, enc)) {
            emit32(sfBit(rd.wide) | (1u << 29) | 0x12000000u | (enc << 10) | field(31, 5) | static_cast<uint32_t>(rd.num));
            return;
        }
        rangeFail("'mov' immediate " + hexText(u) +
                  " can't be encoded in one instruction (not a 16-bit chunk, its inverse, or a bitmask immediate)");
        emit32(0);
    }

    void emitBitfield(bool wide, uint32_t opc, int immr, int imms, int rn, int rd) {
        emit32(sfBit(wide) | (opc << 29) | 0x13000000u | (wide ? 0x00400000u : 0u) | field(immr & 63, 16) |
               field(imms & 63, 10) | field(rn, 5) | static_cast<uint32_t>(rd));
    }

    // sbfm/bfm/ubfm rd, rn, immr, imms.
    void encBitfield(uint32_t opc) {
        arity(4, 4, "rd, rn, immr, imms");
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        int ds = rd.wide ? 64 : 32;
        int immr = static_cast<int>(constantIn(2, 0, ds - 1, "immr"));
        int imms = static_cast<int>(constantIn(3, 0, ds - 1, "imms"));
        emitBitfield(rd.wide, opc, immr, imms, rn.num, rd.num);
    }

    // sbfx/ubfx/bfxil (extract) and sbfiz/ubfiz/bfi (insert) rd, rn, lsb, width.
    void encBitfieldAlias(uint32_t opc, bool insert) {
        arity(4, 4, "rd, rn, lsb, width");
        GReg rd = reg(0, -1);
        GReg rn = reg(1, rd.wide ? 1 : 0);
        int ds = rd.wide ? 64 : 32;
        int lsb = static_cast<int>(constantIn(2, 0, ds - 1, "lsb"));
        int width = static_cast<int>(constantIn(3, 1, ds, "width"));
        if (lsb + width > ds) {
            rangeFail("'" + mn_ + "' lsb " + std::to_string(lsb) + " + width " + std::to_string(width) + " exceeds " +
                      std::to_string(ds) + " bits");
        }
        if (insert) {
            emitBitfield(rd.wide, opc, (ds - lsb) % ds, width - 1, rn.num, rd.num);
        } else {
            emitBitfield(rd.wide, opc, lsb, lsb + width - 1, rn.num, rd.num);
        }
    }

    // sxtb/sxth/sxtw/uxtb/uxth rd, wn.
    void encExtendAlias(uint32_t opc, int imms, bool rd64Only, bool rd32Only) {
        arity(2, 2, "rd, wn");
        GReg rd = reg(0, rd64Only ? 1 : rd32Only ? 0 : -1);
        GReg rn = reg(1, 0);
        emitBitfield(rd.wide, opc, 0, imms, rn.num, rd.num);
    }

    void emitDp2(bool wide, int opcode, int rm, int rn, int rd) {
        emit32(sfBit(wide) | 0x1AC00000u | field(rm, 16) | field(opcode, 10) | field(rn, 5) | static_cast<uint32_t>(rd));
    }

    // lsl/lsr/asr/ror rd, rn, rm|imm.
    void encShiftAlias(int type) {
        arity(3, 3, "rd, rn, rm | rd, rn, imm");
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        if (isReg(2)) {
            GReg rm = reg(2, w);
            emitDp2(rd.wide, 8 + type, rm.num, rn.num, rd.num);
            return;
        }
        int ds = rd.wide ? 64 : 32;
        int sh = static_cast<int>(constantIn(2, 0, ds - 1, "shift amount"));
        switch (type) {
            case 0:
                emitBitfield(rd.wide, 2, (ds - sh) % ds, ds - 1 - sh, rn.num, rd.num);
                return;
            case 1:
                emitBitfield(rd.wide, 2, sh, ds - 1, rn.num, rd.num);
                return;
            case 2:
                emitBitfield(rd.wide, 0, sh, ds - 1, rn.num, rd.num);
                return;
            default:
                emitExtr(rd.wide, rn.num, sh, rn.num, rd.num);
                return;
        }
    }

    void emitExtr(bool wide, int rm, int lsb, int rn, int rd) {
        emit32(sfBit(wide) | 0x13800000u | (wide ? 0x00400000u : 0u) | field(rm, 16) | field(lsb & 63, 10) | field(rn, 5) |
               static_cast<uint32_t>(rd));
    }

    void encExtr() {
        arity(4, 4, "rd, rn, rm, lsb");
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        GReg rm = reg(2, w);
        int lsb = static_cast<int>(constantIn(3, 0, rd.wide ? 63 : 31, "lsb"));
        emitExtr(rd.wide, rm.num, lsb, rn.num, rd.num);
    }

    void encDp2(int opcode) {
        arity(3, 3, "rd, rn, rm");
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        GReg rm = reg(2, w);
        emitDp2(rd.wide, opcode, rm.num, rn.num, rd.num);
    }

    // crc32b/h/w/x and crc32cb/h/w/x wd, wn, wm (xm for the x forms).
    void encCrc(int opcode, bool x) {
        arity(3, 3, x ? "wd, wn, xm" : "wd, wn, wm");
        GReg rd = reg(0, 0);
        GReg rn = reg(1, 0);
        GReg rm = reg(2, x ? 1 : 0);
        emitDp2(x, opcode, rm.num, rn.num, rd.num);
    }

    // rbit/rev16/rev/rev32/clz/cls rd, rn.
    void encDp1(int opcode32, int opcode64) {
        arity(2, 2, "rd, rn");
        GReg rd = reg(0, opcode32 < 0 ? 1 : -1);
        GReg rn = reg(1, rd.wide ? 1 : 0);
        int opcode = rd.wide ? opcode64 : opcode32;
        emit32(sfBit(rd.wide) | 0x5AC00000u | field(opcode, 10) | field(rn.num, 5) | static_cast<uint32_t>(rd.num));
    }

    void emitDp3(bool wide, int op31, bool o0, int rm, int ra, int rn, int rd) {
        emit32(sfBit(wide) | 0x1B000000u | field(op31, 21) | field(rm, 16) | (o0 ? 0x8000u : 0u) | field(ra, 10) |
               field(rn, 5) | static_cast<uint32_t>(rd));
    }

    // madd/msub rd, rn, rm, ra; mul/mneg rd, rn, rm.
    void encMulAdd(bool o0, bool hasRa) {
        if (hasRa) {
            arity(4, 4, "rd, rn, rm, ra");
        } else {
            arity(3, 3, "rd, rn, rm");
        }
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        GReg rm = reg(2, w);
        int ra = hasRa ? reg(3, w).num : 31;
        emitDp3(rd.wide, 0, o0, rm.num, ra, rn.num, rd.num);
    }

    // smaddl/smsubl/umaddl/umsubl xd, wn, wm, xa; smull/smnegl/umull/umnegl xd, wn, wm.
    void encMulLong(int op31, bool o0, bool hasRa) {
        if (hasRa) {
            arity(4, 4, "xd, wn, wm, xa");
        } else {
            arity(3, 3, "xd, wn, wm");
        }
        GReg rd = reg(0, 1);
        GReg rn = reg(1, 0);
        GReg rm = reg(2, 0);
        int ra = hasRa ? reg(3, 1).num : 31;
        emitDp3(true, op31, o0, rm.num, ra, rn.num, rd.num);
    }

    void encMulHigh(int op31) {
        arity(3, 3, "xd, xn, xm");
        GReg rd = reg(0, 1);
        GReg rn = reg(1, 1);
        GReg rm = reg(2, 1);
        emitDp3(true, op31, false, rm.num, 31, rn.num, rd.num);
    }

    void emitCondSel(bool wide, bool op, int op2, int rm, int c, int rn, int rd) {
        emit32(sfBit(wide) | (op ? 0x40000000u : 0u) | 0x1A800000u | field(rm, 16) | field(c, 12) | field(op2, 10) |
               field(rn, 5) | static_cast<uint32_t>(rd));
    }

    // csel/csinc/csinv/csneg rd, rn, rm, cond.
    void encCondSel(bool op, int op2) {
        arity(4, 4, "rd, rn, rm, cond");
        GReg rd = reg(0, -1);
        int w = rd.wide ? 1 : 0;
        GReg rn = reg(1, w);
        GReg rm = reg(2, w);
        emitCondSel(rd.wide, op, op2, rm.num, cond(3, true), rn.num, rd.num);
    }

    // cset/csetm rd, cond.
    void encCset(bool op) {
        arity(2, 2, "rd, cond");
        GReg rd = reg(0, -1);
        emitCondSel(rd.wide, op, op ? 0 : 1, 31, cond(1, false) ^ 1, 31, rd.num);
    }

    // cinc/cinv/cneg rd, rn, cond.
    void encCondUnary(bool op, int op2) {
        arity(3, 3, "rd, rn, cond");
        GReg rd = reg(0, -1);
        GReg rn = reg(1, rd.wide ? 1 : 0);
        emitCondSel(rd.wide, op, op2, rn.num, cond(2, false) ^ 1, rn.num, rd.num);
    }

    // ccmp/ccmn rn, rm|imm5, nzcv, cond.
    void encCondCompare(bool op) {
        arity(4, 4, "rn, rm|imm5, nzcv, cond");
        GReg rn = reg(0, -1);
        bool imm = !isReg(1);
        int second = imm ? static_cast<int>(constantIn(1, 0, 31, "immediate")) : reg(1, rn.wide ? 1 : 0).num;
        int nzcv = static_cast<int>(constantIn(2, 0, 15, "nzcv"));
        int c = cond(3, true);
        emit32(sfBit(rn.wide) | (op ? 0x40000000u : 0u) | 0x3A400000u | field(second & 31, 16) | field(c, 12) |
               (imm ? 0x800u : 0u) | field(rn.num, 5) | static_cast<uint32_t>(nzcv & 15));
    }

    // b/bl label.
    void encBranch(bool link) {
        arity(1, 1, "label");
        std::string external;
        uint32_t imm26 = branchField(0, 26, allowExternal_ ? &external : nullptr);
        if (!external.empty()) {
            relocations_.push_back({static_cast<uint32_t>(offset_), external,
                                    darwinHosted_ ? kArm64DarwinRelocBranch26 : kArm64RelocRel26});
            imm26 = 0;
        }
        emit32((link ? 0x94000000u : 0x14000000u) | imm26);
    }

    void encCondBranch(int c) {
        arity(1, 1, "label");
        emit32(0x54000000u | (branchField(0, 19) << 5) | static_cast<uint32_t>(c));
    }

    void encCompareBranch(bool nonzero) {
        arity(2, 2, "rt, label");
        GReg rt = reg(0, -1);
        emit32(sfBit(rt.wide) | 0x34000000u | (nonzero ? 0x01000000u : 0u) | (branchField(1, 19) << 5) |
               static_cast<uint32_t>(rt.num));
    }

    void encTestBranch(bool nonzero) {
        arity(3, 3, "rt, bit, label");
        GReg rt = reg(0, -1);
        int bit = static_cast<int>(constantIn(1, 0, rt.wide ? 63 : 31, "bit number"));
        emit32(((bit & 32) ? 0x80000000u : 0u) | 0x36000000u | (nonzero ? 0x01000000u : 0u) | field(bit & 31, 19) |
               (branchField(2, 14) << 5) | static_cast<uint32_t>(rt.num));
    }

    // br/blr xn; ret {xn}.
    void encBranchReg(uint32_t base, bool optional) {
        arity(optional ? 0 : 1, 1, optional ? "{xn}" : "xn");
        int rn = 30;
        if (count() == 1) {
            if (!isReg(0)) operandFail(0, "a 64-bit register (x0-x30 or xzr) - branch to a label with 'b'/'bl'");
            rn = reg(0, 1).num;
        }
        emit32(base | field(rn, 5));
    }

    // svc/hvc/smc/brk/hlt/dcps1-3/udf imm16.
    void encImm16(uint32_t base, bool optional) {
        arity(optional ? 0 : 1, 1, optional ? "{imm16}" : "imm16");
        int64_t v = count() == 1 ? constantIn(0, 0, 0xFFFF, "immediate") : 0;
        emit32(base | (static_cast<uint32_t>(v & 0xFFFF) << (base == 0 ? 0 : 5)));
    }

    void encBarrier(uint32_t base, bool isbOnlySy) {
        arity(isbOnlySy ? 0 : 1, 1, isbOnlySy ? "{sy}" : "option");
        int crm = 15;
        if (count() == 1) {
            std::string lower;
            if (singleSymbol(op(0), lower)) {
                crm = barrierOption(lower);
                if (crm < 0 || (isbOnlySy && crm != 15)) {
                    fail("'" + lower + "' isn't a valid '" + mn_ + "' option" +
                         (isbOnlySy ? " (only sy is defined)"
                                    : " (oshld, oshst, osh, nshld, nshst, nsh, ishld, ishst, ish, ld, st, sy or 0-15)"));
                }
            } else {
                crm = static_cast<int>(constantIn(0, 0, 15, "option"));
            }
        }
        emit32(base | field(crm & 15, 8));
    }

    SysReg sysReg(size_t i) {
        std::string lower;
        SysReg r{};
        if (!singleSymbol(op(i), lower)) operandFail(i, "a system register");
        auto it = sysRegs().find(lower);
        if (it != sysRegs().end()) return it->second;
        if (genericSysReg(lower, r)) return r;
        fail("unknown system register '" + op(i).expr[0].text + "'");
    }

    static uint32_t sysRegField(const SysReg &r) {
        return field(r.op0 & 1, 19) | field(r.op1, 16) | field(r.crn, 12) | field(r.crm, 8) | field(r.op2, 5);
    }

    void encMrs() {
        arity(2, 2, "xt, sysreg");
        GReg rt = reg(0, 1);
        SysReg r = sysReg(1);
        if (!r.readable) fail("system register '" + opText(op(1)) + "' is write-only");
        emit32(0xD5300000u | sysRegField(r) | static_cast<uint32_t>(rt.num));
    }

    void encMsr() {
        arity(2, 2, "sysreg, xt | pstatefield, imm");
        std::string lower;
        if (!isReg(1) && singleSymbol(op(0), lower) && (lower == "spsel" || lower == "daifset" || lower == "daifclr")) {
            int op1 = lower == "spsel" ? 0 : 3;
            int op2 = lower == "spsel" ? 5 : lower == "daifset" ? 6 : 7;
            int crm = static_cast<int>(constantIn(1, 0, 15, "immediate"));
            emit32(0xD500401Fu | field(op1, 16) | field(crm & 15, 8) | field(op2, 5));
            return;
        }
        if (singleSymbol(op(0), lower) && (lower == "daifset" || lower == "daifclr")) {
            operandFail(1, "an immediate 0-15");
        }
        SysReg r = sysReg(0);
        if (!r.writable) fail("system register '" + opText(op(0)) + "' is read-only");
        GReg rt = reg(1, 1);
        emit32(0xD5100000u | sysRegField(r) | static_cast<uint32_t>(rt.num));
    }

    int crField(size_t i) {
        std::string lower;
        if (singleSymbol(op(i), lower) && lower.size() >= 2 && lower[0] == 'c') {
            bool digits = std::all_of(lower.begin() + 1, lower.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
            int v = digits ? std::atoi(lower.c_str() + 1) : -1;
            if (digits && v <= 15 && lower.size() <= 3) return v;
        }
        operandFail(i, "a control register name c0-c15");
    }

    // sys op1, cn, cm, op2{, xt}; sysl xt, op1, cn, cm, op2.
    void encSys(bool result) {
        if (result) {
            arity(5, 5, "xt, op1, cn, cm, op2");
        } else {
            arity(4, 5, "op1, cn, cm, op2{, xt}");
        }
        size_t b = result ? 1 : 0;
        int op1 = static_cast<int>(constantIn(b, 0, 7, "op1"));
        int crn = crField(b + 1);
        int crm = crField(b + 2);
        int op2 = static_cast<int>(constantIn(b + 3, 0, 7, "op2"));
        int rt = 31;
        if (result) rt = reg(0, 1).num;
        if (!result && count() == 5) rt = reg(4, 1).num;
        emit32((result ? 0xD5280000u : 0xD5080000u) | field(op1, 16) | field(crn, 12) | field(crm, 8) | field(op2, 5) |
               static_cast<uint32_t>(rt));
    }

    // ic/dc/at/tlbi op{, xt}.
    void encSysAlias(const std::unordered_map<std::string, SysOp> &ops) {
        arity(1, 2, "op{, xt}");
        std::string lower;
        auto it = singleSymbol(op(0), lower) ? ops.find(lower) : ops.end();
        if (it == ops.end()) fail("'" + opText(op(0)) + "' isn't a valid '" + mn_ + "' operation");
        const SysOp &s = it->second;
        int rt = 31;
        if (s.needsRt) {
            if (count() != 2) fail("'" + mn_ + " " + lower + "' needs a register operand");
            rt = reg(1, 1).num;
        } else if (count() != 1) {
            fail("'" + mn_ + " " + lower + "' takes no register operand");
        }
        emit32(0xD5080000u | field(s.op1, 16) | field(s.crn, 12) | field(s.crm, 8) | field(s.op2, 5) | static_cast<uint32_t>(rt));
    }

    // --- loads and stores ---------------------------------------------------
    // One single-register load/store: size (bits 31:30), opc (bits 23:22) and the transfer
    // register's required width.
    struct LdSt {
        int size;
        int opc;
    };

    // Picks size/opc for `mn` from the transfer register's width. Returns false when the width
    // isn't allowed.
    static bool ldstShape(const std::string &base, bool wide, LdSt &s) {
        if (base == "ldr") s = {wide ? 3 : 2, 1};
        else if (base == "str") s = {wide ? 3 : 2, 0};
        else if (base == "ldrb") s = {0, 1};
        else if (base == "strb") s = {0, 0};
        else if (base == "ldrh") s = {1, 1};
        else if (base == "strh") s = {1, 0};
        else if (base == "ldrsb") s = {0, wide ? 2 : 3};
        else if (base == "ldrsh") s = {1, wide ? 2 : 3};
        else if (base == "ldrsw") s = {2, 2};
        else return false;
        bool narrow = base == "ldrb" || base == "strb" || base == "ldrh" || base == "strh";
        if (narrow && wide) return false;
        if (base == "ldrsw" && !wide) return false;
        return true;
    }

    int prfop(size_t i) {
        std::string lower;
        if (singleSymbol(op(i), lower)) {
            int v = prefetchOp(lower);
            if (v < 0) fail("'" + op(i).expr[0].text + "' isn't a prefetch operation (pld|pli|pst, l1|l2|l3, keep|strm)");
            return v;
        }
        return static_cast<int>(constantIn(i, 0, 31, "prefetch operation"));
    }

    void checkWriteback(const Mem &m, int rt) {
        if (!m.base.sp && m.base.num == rt) {
            fail("'" + mn_ + "' writes back to base register x" + std::to_string(m.base.num) +
                 ", which is also the transfer register (unpredictable)");
        }
    }

    // `kind`: 0 = ldr-style (scaled offset, falling back to unscaled), 1 = ldur-style (unscaled
    // only), 2 = ldtr-style (unprivileged).
    void encLoadStore(const std::string &base, int kind) {
        bool prefetch = base == "prfm";
        arity(2, 3, prefetch ? "prfop, address" : "rt, address");
        LdSt s{};
        int rt;
        if (prefetch) {
            s = {3, 2};
            rt = prfop(0);
        } else {
            GReg r = regAny(0, -1);
            if (!ldstShape(base, r.wide, s)) operandFail(0, regDesc(r.wide ? 0 : 1, false));
            checkField(0, r, false);
            rt = r.num;
        }
        if (!op(1).bracketed) {
            if (isReg(1)) operandFail(1, "an address '[xn...]'" + std::string(base == "ldr" || base == "ldrsw" || prefetch ? " or a label" : ""));
            if (kind != 0 || count() != 2 || (base != "ldr" && base != "ldrsw" && !prefetch)) {
                fail("'" + mn_ + "' operand 2 must be an address '[xn...]'" +
                     std::string(kind == 0 && (base == "ldr" || base == "ldrsw") ? " or a label" : ""));
            }
            int opc = prefetch ? 3 : base == "ldrsw" ? 2 : s.size == 3 ? 1 : 0;
            int64_t rel = pcRelative(1);
            if (rel % 4 != 0) rangeFail("literal '" + opText(op(1)) + "' isn't word-aligned");
            if (rel < -(1 << 20) || rel >= (1 << 20)) rangeFail("literal '" + opText(op(1)) + "' is out of the +/-1MB range");
            emit32(field(opc, 30) | 0x18000000u | ((static_cast<uint32_t>(rel / 4) & 0x7FFFFu) << 5) | static_cast<uint32_t>(rt));
            return;
        }
        Mem m = mem(1);
        uint32_t head = field(s.size, 30) | 0x38000000u | field(s.opc, 22);
        if (count() == 3) {
            if (kind != 0) fail("'" + mn_ + "' has no post-indexed form");
            if (m.writeback || m.hasOffset || m.regOffset) fail("a post-indexed address '[xn], imm' can't also have an offset");
            if (prefetch) fail("'prfm' has no post-indexed form");
            checkWriteback(m, rt);
            int64_t imm = constantIn(2, -256, 255, "post-index offset");
            emit32(head | ((static_cast<uint32_t>(imm) & 0x1FFu) << 12) | 0x400u | field(m.base.num, 5) | static_cast<uint32_t>(rt));
            return;
        }
        if (m.regOffset) {
            if (kind != 0) fail("'" + mn_ + "' has no register-offset form");
            int option;
            const std::string &kw = m.mod.keyword;
            if (!m.hasMod || kw == "lsl") option = 3;
            else if (kw == "uxtw") option = 2;
            else if (kw == "sxtw") option = 6;
            else if (kw == "sxtx") option = 7;
            else fail("index extend in '" + opText(op(1)) + "' must be lsl, uxtw, sxtw or sxtx");
            bool needW = option == 2 || option == 6;
            if (m.index.wide == needW) {
                fail("index register in '" + opText(op(1)) + "' must be " +
                     (needW ? "a 32-bit w register with uxtw/sxtw" : "a 64-bit x register with lsl/sxtx"));
            }
            if (kw == "lsl" && !m.mod.hasAmount) fail("'lsl' in '" + opText(op(1)) + "' needs a shift amount");
            int sbit = 0;
            if (m.mod.hasAmount) {
                if (m.mod.amount == s.size && s.size != 0) {
                    sbit = 1;
                } else if (m.mod.amount == 0) {
                    sbit = s.size == 0 ? 1 : 0;
                } else {
                    rangeFail("index shift in '" + opText(op(1)) + "' must be 0 or " + std::to_string(s.size));
                }
            }
            emit32(head | 0x00200800u | field(m.index.num, 16) | field(option, 13) | field(sbit, 12) | field(m.base.num, 5) |
                   static_cast<uint32_t>(rt));
            return;
        }
        if (m.writeback) {
            if (kind != 0 || prefetch) fail("'" + mn_ + "' has no pre-indexed form");
            checkWriteback(m, rt);
            int64_t imm = m.offset;
            if (imm < -256 || imm > 255) rangeFail("pre-index offset " + std::to_string(imm) + " is out of range -256..255");
            emit32(head | ((static_cast<uint32_t>(imm) & 0x1FFu) << 12) | 0xC00u | field(m.base.num, 5) | static_cast<uint32_t>(rt));
            return;
        }
        int64_t imm = m.offset;
        int64_t scale = int64_t{1} << s.size;
        if (kind == 0 && imm >= 0 && imm % scale == 0 && imm / scale <= 4095) {
            emit32(head | 0x01000000u | (static_cast<uint32_t>(imm / scale) << 10) | field(m.base.num, 5) | static_cast<uint32_t>(rt));
            return;
        }
        if (imm < -256 || imm > 255) {
            if (kind == 0) {
                rangeFail("offset " + std::to_string(imm) + " is out of range: '" + mn_ + "' takes a multiple of " +
                          std::to_string(scale) + " in 0.." + std::to_string(4095 * scale) + ", or -256..255");
            } else {
                rangeFail("offset " + std::to_string(imm) + " is out of range -256..255");
            }
        }
        emit32(head | ((static_cast<uint32_t>(imm) & 0x1FFu) << 12) | (kind == 2 ? 0x800u : 0u) | field(m.base.num, 5) |
               static_cast<uint32_t>(rt));
    }

    // ldp/stp/ldpsw/ldnp/stnp rt, rt2, address.
    void encPair(bool load, bool signedWord, bool nonTemporal) {
        arity(3, 4, "rt, rt2, address");
        GReg rt = reg(0, signedWord ? 1 : -1);
        GReg rt2 = reg(1, rt.wide ? 1 : 0);
        Mem m = mem(2);
        if (m.regOffset) fail("'" + mn_ + "' has no register-offset form");
        int opc = signedWord ? 1 : rt.wide ? 2 : 0;
        int scale = signedWord ? 4 : rt.wide ? 8 : 4;
        int type;
        int64_t imm;
        if (count() == 4) {
            if (nonTemporal) fail("'" + mn_ + "' has no post-indexed form");
            if (m.writeback || m.hasOffset) fail("a post-indexed address '[xn], imm' can't also have an offset");
            imm = constant(3, "post-index offset");
            type = 1;
        } else {
            imm = m.offset;
            type = m.writeback ? 3 : 2;
            if (m.writeback && nonTemporal) fail("'" + mn_ + "' has no pre-indexed form");
            if (nonTemporal) type = 0;
        }
        if (load && rt.num == rt2.num) fail("'" + mn_ + "' loads the same register twice (unpredictable)");
        if ((type == 1 || type == 3) && !m.base.sp && (m.base.num == rt.num || m.base.num == rt2.num)) {
            fail("'" + mn_ + "' writes back to base register x" + std::to_string(m.base.num) +
                 ", which is also a transfer register (unpredictable)");
        }
        if (imm % scale != 0 || imm / scale < -64 || imm / scale > 63) {
            rangeFail("'" + mn_ + "' offset " + std::to_string(imm) + " must be a multiple of " + std::to_string(scale) +
                      " in " + std::to_string(-64 * scale) + ".." + std::to_string(63 * scale));
        }
        emit32(field(opc, 30) | 0x28000000u | field(type, 23) | (load ? 0x00400000u : 0u) |
               ((static_cast<uint32_t>(imm / scale) & 0x7Fu) << 15) | field(rt2.num, 10) | field(m.base.num, 5) |
               static_cast<uint32_t>(rt.num));
    }

    GReg exclusiveBase(size_t i) {
        Mem m = mem(i);
        if (m.writeback || m.regOffset) fail("'" + mn_ + "' takes a plain '[xn]' address with no offset");
        if (m.hasOffset && m.offset != 0) rangeFail("'" + mn_ + "' takes a plain '[xn]' address with no offset");
        return m.base;
    }

    // Load/store exclusive and load-acquire/store-release: `size` 0-3 (-1: from rt's width),
    // o2/L/o1/o0 select the instruction; `status` and `pair` add Ws and Rt2 operands.
    void encExclusive(int size, bool o2, bool load, bool pair, bool o0, bool status) {
        size_t n = (status ? 1 : 0) + (pair ? 2 : 1);
        std::string syntax = std::string(status ? "ws, " : "") + (pair ? "rt, rt2, [xn]" : "rt, [xn]");
        arity(n + 1, n + 1, syntax);
        int rs = 31;
        GReg ws;
        if (status) {
            ws = reg(0, 0);
            rs = ws.num;
        }
        size_t t = status ? 1 : 0;
        GReg rt = reg(t, size < 0 ? -1 : (size == 3 ? 1 : 0));
        int sz = size < 0 ? (rt.wide ? 3 : 2) : size;
        int rt2 = 31;
        if (pair) rt2 = reg(t + 1, rt.wide ? 1 : 0).num;
        GReg base = exclusiveBase(n);
        if (status && (ws.num == rt.num || (pair && ws.num == rt2) || (!base.sp && ws.num == base.num))) {
            fail("'" + mn_ + "' status register w" + std::to_string(ws.num) +
                 " is also a source or base register (unpredictable)");
        }
        if (load && pair && rt.num == rt2) fail("'" + mn_ + "' loads the same register twice (unpredictable)");
        emit32(field(sz, 30) | 0x08000000u | (o2 ? 0x00800000u : 0u) | (load ? 0x00400000u : 0u) |
               (pair ? 0x00200000u : 0u) | field(rs, 16) | (o0 ? 0x8000u : 0u) | field(rt2, 10) | field(base.num, 5) |
               static_cast<uint32_t>(rt.num));
    }

    // adr/adrp xd, label.
    void encAdr(bool page) {
        arity(2, 2, "xd, label");
        GReg rd = reg(0, 1);
        int64_t rel;
        if (page) {
            const Operand &target = op(1);
            if (allowExternal_) {
                if (target.bracketed || target.expr.size() != 1 || target.expr[0].kind != SylKind::Symbol ||
                    target.expr[0].sign != 0) {
                    fail("'adrp' target must be a single symbol");
                }
                if (stage_ == 2) {
                    if (!darwinHosted_) fail("'adrp' is only available for hosted macOS objects");
                    relocations_.push_back({static_cast<uint32_t>(offset_), target.expr[0].text, kArm64DarwinRelocPage21});
                }
                emit32(0x90000000u | static_cast<uint32_t>(rd.num));
                return;
            }
            int64_t rel0 = pcRelative(1);
            uint64_t targetAddr = pc() + static_cast<uint64_t>(rel0);
            rel = static_cast<int64_t>((targetAddr & ~0xFFFull) - (pc() & ~0xFFFull)) >> 12;
        } else {
            rel = pcRelative(1);
        }
        if (rel < -(1 << 20) || rel >= (1 << 20)) {
            rangeFail("'" + mn_ + "' target '" + opText(op(1)) + "' is out of range (" +
                      std::string(page ? "+/-4GB" : "+/-1MB") + ")");
        }
        uint32_t u = static_cast<uint32_t>(rel) & 0x1FFFFFu;
        emit32((page ? 0x80000000u : 0u) | ((u & 3u) << 29) | 0x10000000u | ((u >> 2) << 5) | static_cast<uint32_t>(rd.num));
    }

    // addlo rd, rn, symbol: add rd, rn, <low 12 bits of symbol's address>.
    void encAddLo() {
        arity(3, 3, "xd, xn, symbol");
        GReg rd = reg(0, 1, true);
        GReg rn = reg(1, 1, true);
        const Operand &target = op(2);
        if (target.bracketed || target.expr.size() != 1 || target.expr[0].kind != SylKind::Symbol || target.expr[0].sign != 0) {
            fail("'addlo' target must be a single symbol");
        }
        uint32_t lo12 = 0;
        if (allowExternal_) {
            if (stage_ == 2) {
                if (!darwinHosted_) fail("'addlo' is only available for hosted macOS objects");
                relocations_.push_back({static_cast<uint32_t>(offset_), target.expr[0].text, kArm64DarwinRelocPageoff12});
            }
        } else {
            lo12 = static_cast<uint32_t>(evalExpr(target.expr).value & 0xFFFu);
        }
        addSubImm(true, false, false, 0, lo12, rn.num, rd.num);
    }

    // ldind/stind (and b/h/sb/sh variants) base, rt: the zero-offset load/store the code
    // generator emits.
    void encCodegenLdSt(int size, int opc, bool sizeFromRt) {
        arity(2, 2, "xn, rt");
        GReg base = regAny(0, -1, true);
        checkField(0, base, true);
        GReg rt = reg(1, sizeFromRt ? -1 : 0);
        int sz = sizeFromRt ? (rt.wide ? 3 : 2) : size;
        emit32(field(sz, 30) | 0x39000000u | field(opc, 22) | field(base.num, 5) | static_cast<uint32_t>(rt.num));
    }

    void encNoOperands(uint32_t word) {
        if (count() != 0) fail("'" + mn_ + "' takes no operands");
        emit32(word);
    }

    void encodeInstr() {
        const std::string &m = mn_;

        // Data processing - immediate and register.
        if (m == "add" || m == "adds" || m == "sub" || m == "subs") {
            return encAddSub(m[0] == 's', m.size() == 4, true);
        }
        if (m == "cmp" || m == "cmn") return encAddSub(m == "cmp", true, false);
        if (m == "neg" || m == "negs") return encNeg(m == "negs");
        if (m == "adc" || m == "adcs" || m == "sbc" || m == "sbcs") return encAddSubCarry(m[0] == 's', m.size() == 4, false);
        if (m == "ngc" || m == "ngcs") return encAddSubCarry(true, m == "ngcs", true);
        if (m == "and") return encLogical(0, false, true, true);
        if (m == "orr") return encLogical(1, false, true, true);
        if (m == "eor") return encLogical(2, false, true, true);
        if (m == "ands") return encLogical(3, false, true, true);
        if (m == "bic") return encLogical(0, true, true, false);
        if (m == "orn") return encLogical(1, true, true, false);
        if (m == "eon") return encLogical(2, true, true, false);
        if (m == "bics") return encLogical(3, true, true, false);
        if (m == "tst") return encLogical(3, false, false, true);
        if (m == "mvn") return encMvn();
        if (m == "mov") return encMov();
        if (m == "movz") return encMovWide(2);
        if (m == "movn") return encMovWide(0);
        if (m == "movk") return encMovWide(3);
        if (m == "sbfm") return encBitfield(0);
        if (m == "bfm") return encBitfield(1);
        if (m == "ubfm") return encBitfield(2);
        if (m == "sbfx") return encBitfieldAlias(0, false);
        if (m == "bfxil") return encBitfieldAlias(1, false);
        if (m == "ubfx") return encBitfieldAlias(2, false);
        if (m == "sbfiz") return encBitfieldAlias(0, true);
        if (m == "bfi") return encBitfieldAlias(1, true);
        if (m == "ubfiz") return encBitfieldAlias(2, true);
        if (m == "sxtb") return encExtendAlias(0, 7, false, false);
        if (m == "sxth") return encExtendAlias(0, 15, false, false);
        if (m == "sxtw") return encExtendAlias(0, 31, true, false);
        if (m == "uxtb") return encExtendAlias(2, 7, false, true);
        if (m == "uxth") return encExtendAlias(2, 15, false, true);
        if (m == "lsl" || m == "lsr" || m == "asr" || m == "ror") return encShiftAlias(shiftType(m));
        if (m == "lslv" || m == "lsrv" || m == "asrv" || m == "rorv") return encDp2(8 + shiftType(m.substr(0, 3)));
        if (m == "extr") return encExtr();
        if (m == "udiv") return encDp2(2);
        if (m == "sdiv") return encDp2(3);
        static const std::unordered_map<std::string, std::pair<int, bool>> crc = {
            {"crc32b", {16, false}},  {"crc32h", {17, false}},  {"crc32w", {18, false}},  {"crc32x", {19, true}},
            {"crc32cb", {20, false}}, {"crc32ch", {21, false}}, {"crc32cw", {22, false}}, {"crc32cx", {23, true}},
        };
        if (auto it = crc.find(m); it != crc.end()) return encCrc(it->second.first, it->second.second);
        if (m == "rbit") return encDp1(0, 0);
        if (m == "rev16") return encDp1(1, 1);
        if (m == "rev") return encDp1(2, 3);
        if (m == "rev32") return encDp1(-1, 2);
        if (m == "clz") return encDp1(4, 4);
        if (m == "cls") return encDp1(5, 5);
        if (m == "madd" || m == "msub") return encMulAdd(m == "msub", true);
        if (m == "mul" || m == "mneg") return encMulAdd(m == "mneg", false);
        if (m == "smaddl") return encMulLong(1, false, true);
        if (m == "smsubl") return encMulLong(1, true, true);
        if (m == "umaddl") return encMulLong(5, false, true);
        if (m == "umsubl") return encMulLong(5, true, true);
        if (m == "smull") return encMulLong(1, false, false);
        if (m == "smnegl") return encMulLong(1, true, false);
        if (m == "umull") return encMulLong(5, false, false);
        if (m == "umnegl") return encMulLong(5, true, false);
        if (m == "smulh") return encMulHigh(2);
        if (m == "umulh") return encMulHigh(6);
        if (m == "csel") return encCondSel(false, 0);
        if (m == "csinc") return encCondSel(false, 1);
        if (m == "csinv") return encCondSel(true, 0);
        if (m == "csneg") return encCondSel(true, 1);
        if (m == "cset") return encCset(false);
        if (m == "csetm") return encCset(true);
        if (m == "cinc") return encCondUnary(false, 1);
        if (m == "cinv") return encCondUnary(true, 0);
        if (m == "cneg") return encCondUnary(true, 1);
        if (m == "ccmn") return encCondCompare(false);
        if (m == "ccmp") return encCondCompare(true);
        if (m == "adr") return encAdr(false);
        if (m == "adrp") return encAdr(true);

        // Branches, exceptions and system instructions.
        if (m == "b" || m == "bl") return encBranch(m == "bl");
        if (m.size() > 2 && m.compare(0, 2, "b.") == 0) {
            int c = condCode(m.substr(2));
            if (c < 0) fail("'" + m + "' has an invalid condition '" + m.substr(2) + "' (" + kCondList + ")");
            return encCondBranch(c);
        }
        if (m == "cbz" || m == "cbnz") return encCompareBranch(m == "cbnz");
        if (m == "tbz" || m == "tbnz") return encTestBranch(m == "tbnz");
        if (m == "br") return encBranchReg(0xD61F0000u, false);
        if (m == "blr") return encBranchReg(0xD63F0000u, false);
        if (m == "ret") return encBranchReg(0xD65F0000u, true);
        if (m == "eret") return encNoOperands(0xD69F03E0u);
        if (m == "drps") return encNoOperands(0xD6BF03E0u);
        if (m == "svc") return encImm16(0xD4000001u, false);
        if (m == "hvc") return encImm16(0xD4000002u, false);
        if (m == "smc") return encImm16(0xD4000003u, false);
        if (m == "brk") return encImm16(0xD4200000u, false);
        if (m == "hlt") return encImm16(0xD4400000u, false);
        if (m == "dcps1") return encImm16(0xD4A00001u, true);
        if (m == "dcps2") return encImm16(0xD4A00002u, true);
        if (m == "dcps3") return encImm16(0xD4A00003u, true);
        if (m == "udf") return encImm16(0x00000000u, false);
        static const std::unordered_map<std::string, uint32_t> hints = {
            {"nop", 0}, {"yield", 1}, {"wfe", 2}, {"wfi", 3}, {"sev", 4}, {"sevl", 5},
        };
        if (auto it = hints.find(m); it != hints.end()) return encNoOperands(0xD503201Fu | (it->second << 5));
        if (m == "hint") {
            arity(1, 1, "imm7");
            return emit32(0xD503201Fu | (static_cast<uint32_t>(constantIn(0, 0, 127, "immediate")) << 5));
        }
        if (m == "clrex") {
            arity(0, 1, "{imm4}");
            int crm = count() == 1 ? static_cast<int>(constantIn(0, 0, 15, "immediate")) : 15;
            return emit32(0xD503305Fu | field(crm, 8));
        }
        if (m == "dsb") return encBarrier(0xD503309Fu, false);
        if (m == "dmb") return encBarrier(0xD50330BFu, false);
        if (m == "isb") return encBarrier(0xD50330DFu, true);
        if (m == "mrs") return encMrs();
        if (m == "msr") return encMsr();
        if (m == "sys") return encSys(false);
        if (m == "sysl") return encSys(true);
        if (auto it = sysAliases().find(m); it != sysAliases().end()) return encSysAlias(it->second);

        // Loads and stores.
        static const std::unordered_set<std::string> single = {"ldr",  "str",   "ldrb",  "strb", "ldrh",
                                                               "strh", "ldrsb", "ldrsh", "ldrsw", "prfm"};
        if (single.count(m)) return encLoadStore(m, 0);
        static const std::unordered_map<std::string, std::string> unscaled = {
            {"ldur", "ldr"},   {"stur", "str"},     {"ldurb", "ldrb"},   {"sturb", "strb"},   {"ldurh", "ldrh"},
            {"sturh", "strh"}, {"ldursb", "ldrsb"}, {"ldursh", "ldrsh"}, {"ldursw", "ldrsw"}, {"prfum", "prfm"},
        };
        if (auto it = unscaled.find(m); it != unscaled.end()) return encLoadStore(it->second, 1);
        static const std::unordered_map<std::string, std::string> unprivileged = {
            {"ldtr", "ldr"},   {"sttr", "str"},     {"ldtrb", "ldrb"},   {"sttrb", "strb"},   {"ldtrh", "ldrh"},
            {"sttrh", "strh"}, {"ldtrsb", "ldrsb"}, {"ldtrsh", "ldrsh"}, {"ldtrsw", "ldrsw"},
        };
        if (auto it = unprivileged.find(m); it != unprivileged.end()) return encLoadStore(it->second, 2);
        if (m == "ldp" || m == "stp") return encPair(m == "ldp", false, false);
        if (m == "ldpsw") return encPair(true, true, false);
        if (m == "ldnp" || m == "stnp") return encPair(m == "ldnp", false, true);

        // Exclusive and acquire/release: size, o2, L, pair, o0, status.
        struct Excl {
            int size;
            bool o2, load, pair, o0, status;
        };
        static const std::unordered_map<std::string, Excl> excl = {
            {"stxrb", {0, false, false, false, false, true}},  {"stlxrb", {0, false, false, false, true, true}},
            {"ldxrb", {0, false, true, false, false, false}},  {"ldaxrb", {0, false, true, false, true, false}},
            {"stlrb", {0, true, false, false, true, false}},   {"ldarb", {0, true, true, false, true, false}},
            {"stxrh", {1, false, false, false, false, true}},  {"stlxrh", {1, false, false, false, true, true}},
            {"ldxrh", {1, false, true, false, false, false}},  {"ldaxrh", {1, false, true, false, true, false}},
            {"stlrh", {1, true, false, false, true, false}},   {"ldarh", {1, true, true, false, true, false}},
            {"stxr", {-1, false, false, false, false, true}},  {"stlxr", {-1, false, false, false, true, true}},
            {"ldxr", {-1, false, true, false, false, false}},  {"ldaxr", {-1, false, true, false, true, false}},
            {"stlr", {-1, true, false, false, true, false}},   {"ldar", {-1, true, true, false, true, false}},
            {"stxp", {-1, false, false, true, false, true}},   {"stlxp", {-1, false, false, true, true, true}},
            {"ldxp", {-1, false, true, true, false, false}},   {"ldaxp", {-1, false, true, true, true, false}},
        };
        if (auto it = excl.find(m); it != excl.end()) {
            const Excl &e = it->second;
            return encExclusive(e.size, e.o2, e.load, e.pair, e.o0, e.status);
        }

        // The code generator's own spellings.
        if (m == "ldind") return encCodegenLdSt(0, 1, true);
        if (m == "stind") return encCodegenLdSt(0, 0, true);
        if (m == "ldindb") return encCodegenLdSt(0, 1, false);
        if (m == "ldindsb") return encCodegenLdSt(0, 3, false);
        if (m == "stindb") return encCodegenLdSt(0, 0, false);
        if (m == "ldindh") return encCodegenLdSt(1, 1, false);
        if (m == "ldindsh") return encCodegenLdSt(1, 3, false);
        if (m == "stindh") return encCodegenLdSt(1, 0, false);
        if (m == "addlo") return encAddLo();

        if (isLseAtomic(m)) {
            fail("'" + m + "' is an ARMv8.1 LSE atomic instruction; this ARMv8.0-A target doesn't have it");
        }
        if (isFpSimdMnemonic(m)) {
            fail("'" + m + "' is a floating-point/Advanced SIMD instruction; this target doesn't support floating point");
        }
        if (isAarch32Mnemonic(m)) fail("'" + m + "' is an AArch32 instruction, not part of A64");
        if (m.size() == 3 && m[0] == 'b' && condCode(m.substr(1)) >= 0) {
            fail("unknown instruction '" + m + "' (A64 spells a conditional branch 'b." + m.substr(1) + "')");
        }
        fail("unknown instruction '" + m + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint64_t> labels_;
    std::unordered_set<std::string> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint64_t offset_ = 0;
    uint64_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
    bool darwinHosted_;
    std::string mn_;
    const std::vector<Operand> *ops_ = nullptr;
};

// Builds the format-neutral ObjectFile from a completed object-mode
// Assembler.
ObjectFile buildObjectFile(const Assembler &a, bool darwinHosted) {
    ObjectFile obj;
    obj.machineType = darwinHosted ? kArm64DarwinMachine : kArm64CoffMachine;
    const auto &bytesVec = a.bytes();
    const std::string dataStartLabel = "__rcc_macho_data_start";
    uint32_t dataStart = static_cast<uint32_t>(bytesVec.size());
    auto marker = a.labels().find(dataStartLabel);
    if (marker != a.labels().end()) {
        dataStart = static_cast<uint32_t>(marker->second - a.orgBase());
    }
    if (dataStart > bytesVec.size()) fail("data section marker exceeds object text");
    if (darwinHosted) {
        obj.textBytes.assign(bytesVec.begin(), bytesVec.begin() + dataStart);
        obj.dataBytes.assign(bytesVec.begin() + dataStart, bytesVec.end());
    } else {
        obj.textBytes.assign(bytesVec.begin(), bytesVec.end());
    }

    for (const auto &kv : a.labels()) {
        if (kv.first == dataStartLabel) continue;
        uint32_t offset = static_cast<uint32_t>(kv.second - a.orgBase());
        bool isData = darwinHosted && offset >= dataStart;
        obj.symbols.push_back({kv.first, isData ? offset - dataStart : offset,
                               /*isDefined=*/true, /*isData=*/isData});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (darwinHosted && r.offset >= dataStart) {
            fail("relocations in initialized Mach-O data are not supported");
        }
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.offset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the
// codegen's own debugSymbols_ collects.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                           const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint64_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "fn_"/"g_" - see label()
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

}  // namespace

std::string assembleArm64(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleArm64DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleArm64Object(const std::string &asmText, bool darwinHosted) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true, darwinHosted);
    assembler.run(lines);
    return buildObjectFile(assembler, darwinHosted);
}

}  // namespace rcc
