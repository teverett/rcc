#include "SparcAssembler.h"

#include <algorithm>
#include <cctype>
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

// Carries the bare message so a caller can add source-line context before rethrowing.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("SparcAssembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ---------------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// A decimal register index with no leading zero, in 0..max; -1 otherwise.
int smallIndex(const std::string &digits, int max) {
    if (digits.empty() || digits.size() > 2) return -1;
    if (!std::all_of(digits.begin(), digits.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
        return -1;
    }
    if (digits.size() == 2 && digits[0] == '0') return -1;
    int n = std::stoi(digits);
    return n <= max ? n : -1;
}

// Integer register number, or -1. `%r0`-`%r31`, `%g0`-`%g7`, `%o0`-`%o7`, `%l0`-`%l7`,
// `%i0`-`%i7`, `%sp` (%o6) and `%fp` (%i6) are the manual's names; the bare names `g0`, `t0`-`t6`,
// `fp`, `sp` and `lr` are the codegen dialect's (see SparcAssembler.h).
int intReg(const std::string &lower) {
    static const std::unordered_map<std::string, int> dialect = {
        {"g0", 0},  {"t0", 8},  {"t1", 9},  {"t2", 10}, {"t3", 16}, {"t4", 17},
        {"t5", 18}, {"t6", 19}, {"fp", 11}, {"sp", 14}, {"lr", 15},
    };
    if (auto it = dialect.find(lower); it != dialect.end()) return it->second;
    if (lower.size() < 3 || lower[0] != '%') return -1;
    std::string s = lower.substr(1);
    if (s == "sp") return 14;
    if (s == "fp") return 30;
    std::string digits = s.substr(1);
    switch (s[0]) {
        case 'r': return smallIndex(digits, 31);
        case 'g': return smallIndex(digits, 7) < 0 ? -1 : smallIndex(digits, 7);
        case 'o': return smallIndex(digits, 7) < 0 ? -1 : 8 + smallIndex(digits, 7);
        case 'l': return smallIndex(digits, 7) < 0 ? -1 : 16 + smallIndex(digits, 7);
        case 'i': return smallIndex(digits, 7) < 0 ? -1 : 24 + smallIndex(digits, 7);
        default: return -1;
    }
}

int fpReg(const std::string &lower) {
    if (lower.size() < 3 || lower.compare(0, 2, "%f") != 0) return -1;
    return smallIndex(lower.substr(2), 31);
}

// A real SPARC register name written without its '%' (`o0`, `l3`, `r12`), which this
// assembler would otherwise read as an undefined symbol.
bool isUnprefixedRegister(const std::string &lower) {
    if (lower.size() < 2) return false;
    if (lower[0] == 'r') return smallIndex(lower.substr(1), 31) >= 0;
    if (lower[0] == 'g' || lower[0] == 'o' || lower[0] == 'l' || lower[0] == 'i') {
        return smallIndex(lower.substr(1), 7) >= 0;
    }
    return false;
}

enum class Special { Y, Psr, Wim, Tbr, Fsr, Fq, Asr };

bool specialReg(const std::string &lower, Special *kind, int *asr) {
    static const std::unordered_map<std::string, Special> names = {
        {"%y", Special::Y},     {"%psr", Special::Psr}, {"%wim", Special::Wim},
        {"%tbr", Special::Tbr}, {"%fsr", Special::Fsr}, {"%fq", Special::Fq},
    };
    if (auto it = names.find(lower); it != names.end()) {
        *kind = it->second;
        return true;
    }
    if (lower.compare(0, 4, "%asr") == 0) {
        int n = smallIndex(lower.substr(4), 31);
        if (n < 0) fail("unknown register '" + lower + "'");
        *kind = Special::Asr;
        *asr = n;
        return true;
    }
    return false;
}

bool isCoprocessorReg(const std::string &lower) {
    if (lower == "%csr" || lower == "%cq") return true;
    return lower.size() >= 3 && lower.compare(0, 2, "%c") == 0 && smallIndex(lower.substr(2), 31) >= 0;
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

// Reg/FReg/Special: a lone register name. Value: an expression with no register in it
// (a number, an equate, a label, or `%hi(expr)`/`%lo(expr)`). Addr: anything with a register
// term (`%o1+4`, `%o1+%o2`) or anything in brackets; `rs1`/`rs2` are its register terms.
struct Operand {
    enum Kind { Reg, FReg, Spec, Value, Addr } kind = Value;
    bool bracketed = false;
    int reg = -1;
    Special special = Special::Y;
    int asr = 0;
    int rs1 = -1, rs2 = -1;
    std::vector<Syllable> expr;
    enum HiLo { NoHiLo, Hi, Lo } hilo = NoHiLo;
};

void checkNoRegisterInGroup(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Group) {
            checkNoRegisterInGroup(s.group);
        } else if (s.kind == SylKind::Symbol) {
            std::string l = toLower(s.text);
            if (intReg(l) >= 0 || fpReg(l) >= 0) fail("register '" + s.text + "' can't appear inside parentheses");
            if (!l.empty() && l[0] == '%') fail("'" + s.text + "' can't appear inside parentheses");
        }
    }
}

Operand classify(std::vector<Syllable> syls, bool bracketed) {
    Operand op;
    op.bracketed = bracketed;
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        std::string l = toLower(syls[0].text);
        if (int f = fpReg(l); f >= 0) {
            if (bracketed) fail("'" + syls[0].text + "' can't address memory");
            op.kind = Operand::FReg;
            op.reg = f;
            return op;
        }
        if (specialReg(l, &op.special, &op.asr)) {
            if (bracketed) fail("'" + syls[0].text + "' can't address memory");
            op.kind = Operand::Spec;
            return op;
        }
    }
    std::vector<int> regs;
    std::vector<Syllable> rest;
    for (size_t i = 0; i < syls.size(); i++) {
        const Syllable &s = syls[i];
        if (s.kind == SylKind::Group) {
            checkNoRegisterInGroup(s.group);
            rest.push_back(s);
            continue;
        }
        if (s.kind != SylKind::Symbol) {
            rest.push_back(s);
            continue;
        }
        std::string l = toLower(s.text);
        if (int r = intReg(l); r >= 0) {
            if (s.sign == '-') fail("a register can't be subtracted in '" + s.text + "'");
            regs.push_back(r);
            continue;
        }
        if (l == "%hi" || l == "%lo") {
            if (op.hilo != Operand::NoHiLo) fail("only one %hi/%lo per operand");
            if (s.sign == '-') fail("'" + s.text + "(...)' can't be negated");
            if (i + 1 >= syls.size() || syls[i + 1].kind != SylKind::Group || syls[i + 1].sign != 0) {
                fail("'" + s.text + "' must be followed by a parenthesized expression");
            }
            checkNoRegisterInGroup(syls[i + 1].group);
            op.hilo = l == "%hi" ? Operand::Hi : Operand::Lo;
            op.expr = syls[i + 1].group;
            i++;
            continue;
        }
        if (fpReg(l) >= 0) fail("floating-point register '" + s.text + "' can't be part of an address");
        if (isCoprocessorReg(l)) {
            fail("coprocessor register '" + s.text + "' isn't supported: this target has no coprocessor");
        }
        Special sp;
        int asr = 0;
        if (l == "%icc" || l == "%xcc" || l.compare(0, 4, "%fcc") == 0) {
            fail("'" + s.text + "' is a SPARC V9 condition-code register; this target implements SPARC V8");
        }
        if (!l.empty() && l[0] == '%' && !specialReg(l, &sp, &asr)) fail("unknown register '" + s.text + "'");
        if (!l.empty() && l[0] == '%') fail("'" + s.text + "' can't be part of an expression");
        rest.push_back(s);
    }
    if (op.hilo != Operand::NoHiLo && !rest.empty()) {
        fail("an offset must go inside the %hi(...)/%lo(...) parentheses");
    }
    if (op.hilo == Operand::NoHiLo) op.expr = std::move(rest);
    if (regs.size() > 2) fail("an address has at most two register terms");
    if (regs.size() == 2 && !op.expr.empty()) fail("an address is reg+reg or reg+constant, not both");
    if (regs.size() == 1 && op.expr.empty() && op.hilo == Operand::NoHiLo && !bracketed) {
        op.kind = Operand::Reg;
        op.reg = regs[0];
        return op;
    }
    if (regs.empty() && !bracketed) {
        op.kind = Operand::Value;
        return op;
    }
    op.kind = Operand::Addr;
    if (!regs.empty()) op.rs1 = regs[0];
    if (regs.size() == 2) op.rs2 = regs[1];
    return op;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->size != nullptr) fail("a size word before '[' isn't SPARC syntax; the mnemonic gives the size");
    return classify(exprToSyllables(ctx->expr()), ctx->LBRACKET() != nullptr);
}

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Align, Db, Dh, Dw, Instr, DebugLine, AsmLine } kind = None;
    int debugLine = 0;  // DebugLine, AsmLine
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Align (1)/Db/Dh/Dw (N)
    std::string mnemonic;                           // Instr
    bool annul = false;                             // Instr: a `,a` branch suffix
    std::vector<Operand> operands;                  // Instr
    int srcLine = 0;                                // C source line inside an asm block, else 0
    std::string text;                               // statement text, for error messages
};

class ThrowingErrorListener : public antlr4::BaseErrorListener {
   public:
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t line, size_t col, const std::string &msg,
                      std::exception_ptr) override {
        fail(std::to_string(line) + ":" + std::to_string(col) + ": " + msg);
    }
};

// A pseudo-op taking one bare non-negative number (`__line N`, `__asmline N`).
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

// Mnemonics this target deliberately doesn't implement, with the reason.
const std::unordered_map<std::string, std::string> &outOfScope() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        for (const char *m : {"ldx", "stx", "ldxa", "stxa", "ldsw", "lduw", "ldswa", "lduwa", "casa", "casxa", "cas",
                              "casx", "sllx", "srlx", "srax", "mulx", "sdivx", "udivx", "popc", "return", "flushw",
                              "membar", "prefetch", "prefetcha", "saved", "restored", "retry", "done", "rdpr", "wrpr",
                              "illtrap", "brz", "brlez", "brlz", "brnz", "brgz", "brgez", "movrz", "movrlez", "movrlz",
                              "movrnz", "movrgz", "movrgez", "movne", "movnz", "move", "movz", "movg", "movle",
                              "movge", "movl", "movgu", "movleu", "movcc", "movcs", "movpos", "movneg", "movvc",
                              "movvs", "mova", "movn", "fmovd", "fmovq", "fnegd", "fnegq", "fabsd", "fabsq", "fxtos",
                              "fxtod", "fxtoq", "fstox", "fdtox", "fqtox", "ldqf", "stqf", "ldqfa", "stqfa", "ldfa",
                              "stfa", "lddfa", "stdfa", "bpa", "bpn", "bpne", "bpe", "bpg", "bple", "bpge", "bpl",
                              "bpgu", "bpleu", "bpcc", "bpcs", "bppos", "bpneg", "bpvc", "bpvs", "fbpa", "fbpn",
                              "fbpu", "fbpg", "fbpug", "fbpl", "fbpul", "fbplg", "fbpne", "fbpe", "fbpue", "fbpge",
                              "fbpuge", "fble.pt"}) {
            t[m] = "a SPARC V9 instruction; this target implements SPARC V8";
        }
        for (const char *m : {"ldc", "lddc", "ldcsr", "stc", "stdc", "stcsr", "stdcq", "cpop1", "cpop2", "cba", "cbn",
                              "cb3", "cb2", "cb23", "cb1", "cb13", "cb12", "cb123", "cb0", "cb03", "cb02", "cb023",
                              "cb01", "cb013", "cb012"}) {
            t[m] = "a coprocessor instruction; this target has no coprocessor";
        }
        for (const char *m : {"umac", "smac"}) t[m] = "a LEON-specific extension, not part of SPARC V8";
        return t;
    }();
    return table;
}

bool isKnownMnemonic(const std::string &mnemonic);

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
    bool leadingComma = !instr->COMMA().empty() && !instr->operand().empty() &&
                        instr->COMMA(0)->getSymbol()->getTokenIndex() < instr->operand(0)->getStart()->getTokenIndex();
    if (mnemonic == "org" || mnemonic == "align") {
        line.kind = mnemonic == "org" ? Line::Org : Line::Align;
        if (leadingComma || instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("'" + mnemonic + "' needs one plain constant operand");
        }
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db" || mnemonic == "dh") {
        line.kind = mnemonic == "dw" ? Line::Dw : mnemonic == "dh" ? Line::Dh : Line::Db;
        if (instr->operand().empty() || leadingComma) fail("'" + mnemonic + "' needs a list of values");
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
    // Maps the following physical lines onto C source lines starting at N (0 ends the mapping).
    if (mnemonic == "__asmline") {
        line.kind = Line::AsmLine;
        line.debugLine = pseudoOpNumber(instr, mnemonic);
        return line;
    }

    if (auto oos = outOfScope().find(mnemonic); oos != outOfScope().end()) {
        fail("'" + mnemonic + "' is " + oos->second);
    }
    if (!isKnownMnemonic(mnemonic)) fail("unknown instruction '" + mnemonic + "'");
    line.kind = Line::Instr;
    line.mnemonic = mnemonic;
    auto operands = instr->operand();
    for (size_t i = 0; i < operands.size(); i++) {
        if (i == 0 && leadingComma) {
            // `b<cc>,a target`: the operand's first syllable is the suffix, the rest the target.
            std::vector<Syllable> syls = exprToSyllables(operands[0]->expr());
            std::string suffix = syls[0].kind == SylKind::Symbol && syls[0].sign == 0 ? toLower(syls[0].text) : "";
            if (suffix == "pt" || suffix == "pn") {
                fail("branch prediction suffix ',"+ suffix + "' is SPARC V9; this target implements SPARC V8");
            }
            if (suffix != "a" || syls.size() < 2 || operands[0]->LBRACKET()) {
                fail("the only suffix after a mnemonic is ',a' (annul) on a branch");
            }
            syls.erase(syls.begin());
            if (syls[0].sign == '+') syls[0].sign = 0;
            line.annul = true;
            line.operands.push_back(classify(std::move(syls), false));
            continue;
        }
        line.operands.push_back(buildOperand(operands[i]));
    }
    return line;
}

std::string withSourceLine(const Line &line, const std::string &msg) {
    if (line.srcLine <= 0) return msg;
    return "line " + std::to_string(line.srcLine) + ": asm { ... }: " + msg + " in '" + line.text + "'";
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
    int mappedLine = 0;
    size_t markerPhysLine = 0;
    for (auto *lineCtx : prog->line()) {
        size_t phys = lineCtx->getStart()->getLine();
        int srcLine = mappedLine > 0 ? mappedLine + static_cast<int>(phys - markerPhysLine - 1) : 0;
        Line line;
        try {
            line = buildLine(lineCtx, input);
        } catch (const AsmError &e) {
            Line ctxLine;
            ctxLine.srcLine = srcLine;
            ctxLine.text = input.getText(
                antlr4::misc::Interval(lineCtx->getStart()->getStartIndex(), lineCtx->getStop()->getStopIndex()));
            while (!ctxLine.text.empty() && std::isspace(static_cast<unsigned char>(ctxLine.text.back()))) {
                ctxLine.text.pop_back();
            }
            size_t first = ctxLine.text.find_first_not_of(" \t");
            ctxLine.text = first == std::string::npos ? "" : ctxLine.text.substr(first);
            fail(withSourceLine(ctxLine, e.msg));
        }
        if (line.kind == Line::AsmLine) {
            mappedLine = line.debugLine;
            markerPhysLine = phys;
            continue;
        }
        line.srcLine = srcLine;
        lines.push_back(std::move(line));
    }
    return lines;
}

// A pending fixup, turned into an ObjRelocation once assembly is done.
struct Relocation {
    uint32_t offset;
    std::string symbolName;
    uint16_t kind;
};

// --- Instruction tables (The SPARC Architecture Manual, Version 8, Appendix B and the opcode
// maps of Appendix F) ----------------------------------------------------------------------

enum class Shape {
    Alu,        // rs1, reg_or_imm, rd
    Shift,      // rs1, reg_or_shcnt, rd
    SaveRestore,// rs1, reg_or_imm, rd, or no operands
    Load,       // [address], rd
    LoadAlt,    // [regaddr], asi, rd
    Store,      // rd, [address]
    StoreAlt,   // rd, [regaddr], asi
    Branch,     // label (Bicc, cond in `code`)
    FBranch,    // label (FBfcc, cond in `code`)
    Trap,       // software_trap# (Ticc, cond in `code`)
    FpUnary,    // fregrs2, fregrd (FPop1, opf in `code`)
    FpBinary,   // fregrs1, fregrs2, fregrd (FPop1)
    FpCompare,  // fregrs1, fregrs2 (FPop2)
};

// Floating-point operand widths: a double register number must be even, a quad one a multiple
// of four (Section 4.1 of the manual).
enum class FpW : uint8_t { S = 1, D = 2, Q = 4 };

struct InstrSpec {
    Shape shape;
    uint8_t op3 = 0;
    uint16_t code = 0;  // cond for Branch/FBranch/Trap, opf for FP operates
    FpW rs1 = FpW::S, rs2 = FpW::S, rd = FpW::S;
    bool evenRd = false;  // LDD/STD/LDDA/STDA: an integer register pair
};

using InstrTable = std::unordered_map<std::string, InstrSpec>;

const InstrTable &instrTable() {
    static const InstrTable table = [] {
        InstrTable t;
        for (const auto &[mn, op3] : std::vector<std::pair<std::string, uint8_t>>{
                 {"add", 0x00},     {"and", 0x01},      {"or", 0x02},       {"xor", 0x03},     {"sub", 0x04},
                 {"andn", 0x05},    {"orn", 0x06},      {"xnor", 0x07},     {"addx", 0x08},    {"umul", 0x0A},
                 {"smul", 0x0B},    {"subx", 0x0C},     {"udiv", 0x0E},     {"sdiv", 0x0F},    {"addcc", 0x10},
                 {"andcc", 0x11},   {"orcc", 0x12},     {"xorcc", 0x13},    {"subcc", 0x14},   {"andncc", 0x15},
                 {"orncc", 0x16},   {"xnorcc", 0x17},   {"addxcc", 0x18},   {"umulcc", 0x1A},  {"smulcc", 0x1B},
                 {"subxcc", 0x1C},  {"udivcc", 0x1E},   {"sdivcc", 0x1F},   {"taddcc", 0x20},  {"tsubcc", 0x21},
                 {"taddcctv", 0x22}, {"tsubcctv", 0x23}, {"mulscc", 0x24}}) {
            t[mn] = {Shape::Alu, op3};
        }
        t["sll"] = {Shape::Shift, 0x25};
        t["srl"] = {Shape::Shift, 0x26};
        t["sra"] = {Shape::Shift, 0x27};
        t["save"] = {Shape::SaveRestore, 0x3C};
        t["restore"] = {Shape::SaveRestore, 0x3D};
        for (const auto &[mn, op3] : std::vector<std::pair<std::string, uint8_t>>{
                 {"ld", 0x00}, {"ldub", 0x01}, {"lduh", 0x02}, {"ldd", 0x03}, {"ldsb", 0x09}, {"ldsh", 0x0A},
                 {"ldstub", 0x0D}, {"swap", 0x0F}}) {
            t[mn] = {Shape::Load, op3};
        }
        t["ldd"].evenRd = true;
        for (const auto &[mn, op3] : std::vector<std::pair<std::string, uint8_t>>{
                 {"lda", 0x10}, {"lduba", 0x11}, {"lduha", 0x12}, {"ldda", 0x13}, {"ldsba", 0x19}, {"ldsha", 0x1A},
                 {"ldstuba", 0x1D}, {"swapa", 0x1F}}) {
            t[mn] = {Shape::LoadAlt, op3};
        }
        t["ldda"].evenRd = true;
        for (const auto &[mn, op3] : std::vector<std::pair<std::string, uint8_t>>{
                 {"st", 0x04}, {"stb", 0x05}, {"stub", 0x05}, {"stsb", 0x05}, {"sth", 0x06}, {"stuh", 0x06},
                 {"stsh", 0x06}, {"std", 0x07}}) {
            t[mn] = {Shape::Store, op3};
        }
        t["std"].evenRd = true;
        for (const auto &[mn, op3] : std::vector<std::pair<std::string, uint8_t>>{
                 {"sta", 0x14}, {"stba", 0x15}, {"stuba", 0x15}, {"stsba", 0x15}, {"stha", 0x16}, {"stuha", 0x16},
                 {"stsha", 0x16}, {"stda", 0x17}}) {
            t[mn] = {Shape::StoreAlt, op3};
        }
        t["stda"].evenRd = true;
        // Bicc conditions (Table F-7), with the manual's synonyms and this dialect's
        // beq/blt/bgt/bltu/bgtu spellings.
        for (const auto &[mn, cond] : std::vector<std::pair<std::string, uint8_t>>{
                 {"bn", 0x0},  {"be", 0x1},   {"bz", 0x1},   {"beq", 0x1},  {"ble", 0x2},  {"bl", 0x3},
                 {"blt", 0x3}, {"bleu", 0x4}, {"bcs", 0x5},  {"blu", 0x5},  {"bltu", 0x5}, {"bneg", 0x6},
                 {"bvs", 0x7}, {"ba", 0x8},   {"b", 0x8},    {"bne", 0x9},  {"bnz", 0x9},  {"bg", 0xA},
                 {"bgt", 0xA}, {"bge", 0xB},  {"bgu", 0xC},  {"bgtu", 0xC}, {"bcc", 0xD},  {"bgeu", 0xD},
                 {"bpos", 0xE}, {"bvc", 0xF}}) {
            t[mn] = {Shape::Branch, 0, cond};
        }
        for (const auto &[mn, cond] : std::vector<std::pair<std::string, uint8_t>>{
                 {"fbn", 0x0},  {"fbne", 0x1},  {"fbnz", 0x1},  {"fblg", 0x2},  {"fbul", 0x3}, {"fbl", 0x4},
                 {"fbug", 0x5}, {"fbg", 0x6},   {"fbu", 0x7},   {"fba", 0x8},   {"fbe", 0x9},  {"fbz", 0x9},
                 {"fbue", 0xA}, {"fbge", 0xB},  {"fbuge", 0xC}, {"fble", 0xD},  {"fbule", 0xE}, {"fbo", 0xF}}) {
            t[mn] = {Shape::FBranch, 0, cond};
        }
        for (const auto &[mn, cond] : std::vector<std::pair<std::string, uint8_t>>{
                 {"tn", 0x0},  {"te", 0x1},   {"tz", 0x1},   {"tle", 0x2},  {"tl", 0x3},   {"tleu", 0x4},
                 {"tcs", 0x5}, {"tlu", 0x5},  {"tneg", 0x6}, {"tvs", 0x7},  {"ta", 0x8},   {"tne", 0x9},
                 {"tnz", 0x9}, {"tg", 0xA},   {"tge", 0xB},  {"tgu", 0xC},  {"tcc", 0xD},  {"tgeu", 0xD},
                 {"tpos", 0xE}, {"tvc", 0xF}}) {
            t[mn] = {Shape::Trap, 0x3A, cond};
        }
        auto un = [&t](const char *mn, uint16_t opf, FpW rs2, FpW rd) {
            InstrSpec s{Shape::FpUnary, 0x34, opf};
            s.rs2 = rs2;
            s.rd = rd;
            t[mn] = s;
        };
        un("fitos", 0xC4, FpW::S, FpW::S);
        un("fitod", 0xC8, FpW::S, FpW::D);
        un("fitoq", 0xCC, FpW::S, FpW::Q);
        un("fstoi", 0xD1, FpW::S, FpW::S);
        un("fdtoi", 0xD2, FpW::D, FpW::S);
        un("fqtoi", 0xD3, FpW::Q, FpW::S);
        un("fstod", 0xC9, FpW::S, FpW::D);
        un("fstoq", 0xCD, FpW::S, FpW::Q);
        un("fdtos", 0xC6, FpW::D, FpW::S);
        un("fdtoq", 0xCE, FpW::D, FpW::Q);
        un("fqtos", 0xC7, FpW::Q, FpW::S);
        un("fqtod", 0xCB, FpW::Q, FpW::D);
        un("fmovs", 0x01, FpW::S, FpW::S);
        un("fnegs", 0x05, FpW::S, FpW::S);
        un("fabss", 0x09, FpW::S, FpW::S);
        un("fsqrts", 0x29, FpW::S, FpW::S);
        un("fsqrtd", 0x2A, FpW::D, FpW::D);
        un("fsqrtq", 0x2B, FpW::Q, FpW::Q);
        auto bin = [&t](const char *mn, uint16_t opf, FpW src, FpW rd) {
            InstrSpec s{Shape::FpBinary, 0x34, opf};
            s.rs1 = src;
            s.rs2 = src;
            s.rd = rd;
            t[mn] = s;
        };
        bin("fadds", 0x41, FpW::S, FpW::S);
        bin("faddd", 0x42, FpW::D, FpW::D);
        bin("faddq", 0x43, FpW::Q, FpW::Q);
        bin("fsubs", 0x45, FpW::S, FpW::S);
        bin("fsubd", 0x46, FpW::D, FpW::D);
        bin("fsubq", 0x47, FpW::Q, FpW::Q);
        bin("fmuls", 0x49, FpW::S, FpW::S);
        bin("fmuld", 0x4A, FpW::D, FpW::D);
        bin("fmulq", 0x4B, FpW::Q, FpW::Q);
        bin("fdivs", 0x4D, FpW::S, FpW::S);
        bin("fdivd", 0x4E, FpW::D, FpW::D);
        bin("fdivq", 0x4F, FpW::Q, FpW::Q);
        bin("fsmuld", 0x69, FpW::S, FpW::D);
        bin("fdmulq", 0x6E, FpW::D, FpW::Q);
        auto cmp = [&t](const char *mn, uint16_t opf, FpW w) {
            InstrSpec s{Shape::FpCompare, 0x35, opf};
            s.rs1 = w;
            s.rs2 = w;
            t[mn] = s;
        };
        cmp("fcmps", 0x51, FpW::S);
        cmp("fcmpd", 0x52, FpW::D);
        cmp("fcmpq", 0x53, FpW::Q);
        cmp("fcmpes", 0x55, FpW::S);
        cmp("fcmped", 0x56, FpW::D);
        cmp("fcmpeq", 0x57, FpW::Q);
        return t;
    }();
    return table;
}

// Instructions encoded outside instrTable(): the synthetic ones, the codegen dialect's, and the
// one-of-a-kind formats.
bool isKnownMnemonic(const std::string &mnemonic) {
    static const std::unordered_set<std::string> others = {
        "nop",   "set",    "cmp",     "tst",    "jmp",    "ret",     "retl",   "not",   "neg",   "inc",
        "inccc", "dec",    "deccc",   "btst",   "bset",   "bclr",    "btog",   "clr",   "clrb",  "clrh",
        "mov",   "ldind",  "ldindb",  "ldindsb", "ldindh", "ldindsh", "stind",  "stindb", "stindh", "sethi",
        "unimp", "call",   "jmpl",    "rett",   "flush",  "stbar",   "rd",     "wr",
    };
    return others.count(mnemonic) > 0 || instrTable().count(mnemonic) > 0;
}

// Delayed control-transfer instructions: the word after one is its delay slot.
bool isDelayedTransfer(const std::string &mnemonic) {
    static const std::unordered_set<std::string> extra = {"call", "jmpl", "jmp", "ret", "retl", "rett"};
    if (extra.count(mnemonic)) return true;
    auto it = instrTable().find(mnemonic);
    return it != instrTable().end() && (it->second.shape == Shape::Branch || it->second.shape == Shape::FBranch);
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
    const std::unordered_set<std::string> &equates() const { return equates_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs from every `__line N`, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        prevTransfer_.clear();
        definedThisPass_.clear();
        for (size_t i = 0; i < lines.size(); i++) {
            try {
                processLine(lines[i], i + 1 < lines.size() ? &lines[i + 1] : nullptr);
            } catch (const AsmError &e) {
                fail(withSourceLine(lines[i], e.msg));
            }
        }
    }

    uint32_t here() const { return orgBase_ + offset_; }

    void requireAligned(uint32_t align, const std::string &what) {
        if ((here() & (align - 1)) != 0) {
            fail(what + " at misaligned address 0x" + hexOf(here()) + " (put 'align " + std::to_string(align) +
                 "' before it)");
        }
    }

    static std::string hexOf(uint32_t v) {
        std::ostringstream o;
        o << std::hex << v;
        return o.str();
    }

    void processLine(const Line &line, const Line *next) {
        if (line.kind == Line::Align) {
            int64_t a = constantIn(valueOf(line.exprList.at(0)), 1, 4096, "'align' boundary");
            if ((a & (a - 1)) != 0) fail("'align' boundary " + std::to_string(a) + " isn't a power of two");
            while ((here() % static_cast<uint32_t>(a)) != 0) emit8(0);
            prevTransfer_.clear();
        }
        for (const auto &lbl : line.labels) defineLabel(lbl);
        switch (line.kind) {
            case Line::None:
            case Line::AsmLine:
            case Line::Align:
                return;
            case Line::Equate:
                if (!definedThisPass_.insert(line.equateName).second) {
                    fail("symbol '" + line.equateName + "' is defined twice");
                }
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                equates_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                prevTransfer_.clear();
                return;
            case Line::Dw:
                prevTransfer_.clear();
                requireAligned(4, "'dw'");
                for (const auto &e : line.exprList) {
                    std::string externalName;
                    bool needsBaseShift = false;
                    uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
                    if (stage_ == 2 && allowExternal_) {
                        if (needsBaseShift) relocations_.push_back({offset_, "..", kSparcRelocAbs32});
                        if (!externalName.empty()) relocations_.push_back({offset_, externalName, kSparcRelocAbs32});
                    }
                    emit32(v);
                }
                return;
            case Line::Db:
                prevTransfer_.clear();
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(constantIn(valueOf(e), -128, 255, "'db' value")));
                return;
            case Line::Dh:
                prevTransfer_.clear();
                requireAligned(2, "'dh'");
                for (const auto &e : line.exprList) {
                    emit16(static_cast<uint16_t>(constantIn(valueOf(e), -32768, 65535, "'dh' value")));
                }
                return;
            case Line::Instr: {
                bool transfer = isDelayedTransfer(line.mnemonic);
                if (!prevTransfer_.empty()) {
                    if (transfer) {
                        fail("'" + line.mnemonic + "' in the delay slot of '" + prevTransfer_ +
                             "' (a DCTI couple) isn't supported; put another instruction (e.g. 'nop') in the slot");
                    }
                    if (line.mnemonic == "set" && setWords(line.operands) == 2) {
                        fail("'set' expands to two instructions here, so it can't fill the delay slot of '" +
                             prevTransfer_ + "'");
                    }
                }
                requireAligned(4, "instruction");
                if (line.annul && !(transfer && instrTable().count(line.mnemonic))) {
                    fail("',a' (annul) only applies to a Bicc or FBfcc branch, not '" + line.mnemonic + "'");
                }
                encodeInstr(line, next);
                prevTransfer_ = transfer ? line.mnemonic : "";
                return;
            }
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({here(), line.debugLine});
                return;
        }
    }

    void defineLabel(const std::string &lbl) {
        std::string l = toLower(lbl);
        if (intReg(l) >= 0 || fpReg(l) >= 0 || (!l.empty() && l[0] == '%')) {
            fail("'" + lbl + "' is a register name and can't be a label");
        }
        if (!definedThisPass_.insert(lbl).second) fail("label '" + lbl + "' is defined twice");
        labels_[lbl] = here();
    }

    // --- expressions ---------------------------------------------------
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress, externalName, needsBaseShift);
            if (wasExternal && externalName) {
                if (!externalName->empty() && *externalName != syl.text) {
                    fail("an expression can name at most one undefined symbol");
                }
                *externalName = syl.text;
            }
            if (wasLocalAddress && needsBaseShift) *needsBaseShift = true;
            if (syl.sign == '-') {
                if (wasExternal || wasLocalAddress) fail("an address can't be subtracted");
                total -= v;
            } else {
                total += v;
            }
        }
        if (externalName && needsBaseShift && !externalName->empty() && *needsBaseShift) {
            fail("an expression can't add a symbol from another object to an address in this one");
        }
        return total;
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress, std::string *externalName,
                             bool *needsBaseShift) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group, externalName, needsBaseShift);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            try {
                unsigned long long v = (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X'))
                                           ? std::stoull(t.substr(2), nullptr, 16)
                                           : std::stoull(t);
                if (v > 0xFFFFFFFFull) throw std::out_of_range(t);
                return static_cast<uint32_t>(v);
            } catch (const std::logic_error &) {
                fail("number '" + t + "' doesn't fit in 32 bits");
            }
        }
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
            failUndefined(syl.text);
        }
        return 0;
    }

    [[noreturn]] static void failUndefined(const std::string &name) {
        if (isUnprefixedRegister(toLower(name))) {
            fail("undefined symbol '" + name + "' (SPARC register names take a '%' prefix: '%" + name + "')");
        }
        fail("undefined symbol '" + name + "'");
    }

    // True when every symbol in the expression is an `=` equate (so its value is a constant).
    bool isConstant(const std::vector<Syllable> &syls) const {
        for (const auto &s : syls) {
            if (s.kind == SylKind::Symbol && !equates_.count(s.text)) {
                // Not yet seen on pass 1 (a forward equate): decided on pass 2.
                if (stage_ == 1 && !labels_.count(s.text)) continue;
                if (!labels_.count(s.text) && !allowExternal_) failUndefined(s.text);
                return false;
            }
            if (s.kind == SylKind::Group && !isConstant(s.group)) return false;
        }
        return true;
    }

    static Operand valueOf(const std::vector<Syllable> &e) {
        Operand op;
        op.kind = Operand::Value;
        op.expr = e;
        return op;
    }

    int64_t signedValue(const std::vector<Syllable> &syls) {
        int64_t v = 0;
        for (const auto &s : syls) {
            int64_t part;
            if (s.kind == SylKind::Group) {
                part = signedValue(s.group);
            } else {
                bool ext = false, local = false;
                part = static_cast<int64_t>(resolveSyllable(s, &ext, &local, nullptr, nullptr));
            }
            v += s.sign == '-' ? -part : part;
        }
        return v;
    }

    int64_t constantValue(const Operand &op, const std::string &what) {
        if (op.kind == Operand::Reg || op.kind == Operand::FReg || op.kind == Operand::Spec) {
            fail(what + " must be a constant, not a register");
        }
        if (op.kind == Operand::Addr) fail(what + " must be a constant, not an address");
        if (op.hilo != Operand::NoHiLo) fail(what + " can't be a %hi/%lo operand");
        if (!isConstant(op.expr)) fail(what + " must be a constant, not an address");
        return signedValue(op.expr);
    }

    int64_t constantIn(const Operand &op, int64_t lo, int64_t hi, const std::string &what) {
        int64_t v = constantValue(op, what);
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail(what + " " + std::to_string(v) + " out of " + std::to_string(lo) + ".." + std::to_string(hi));
        }
        return v;
    }

    // `%hi(expr)`/`%lo(expr)`: the upper 22 / lower 10 bits of the expression's value, with a
    // relocation at `site` when the expression names an address.
    uint32_t hiLoField(const Operand &op, uint32_t site) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t full = evalExpr(op.expr, &externalName, &needsBaseShift);
        uint16_t kind = op.hilo == Operand::Hi ? kSparcRelocHi : kSparcRelocLo;
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({site, "..", kind});
            if (!externalName.empty()) relocations_.push_back({site, externalName, kind});
        }
        return op.hilo == Operand::Hi ? (full >> 10) & 0x3FFFFFu : full & 0x3FFu;
    }

    // --- word emission -------------------------------------------------
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint16_t v) {
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        offset_ += 2;
    }
    void emit32(uint32_t v) {
        bytes_.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        offset_ += 4;
    }

    // Format 3: op(2) rd(5) op3(6) rs1(5) i(1) [asi(8) rs2(5) | simm13(13)].
    static uint32_t fmt3(uint32_t op, uint32_t rd, uint32_t op3, uint32_t rs1, uint32_t low14) {
        return (op << 30) | (rd << 25) | (op3 << 19) | (rs1 << 14) | low14;
    }

    // --- operand helpers -------------------------------------------------
    static void arity(const std::vector<Operand> &ops, size_t lo, size_t hi, const std::string &mnemonic) {
        if (ops.size() >= lo && ops.size() <= hi) return;
        std::string n = lo == hi ? std::to_string(lo) : std::to_string(lo) + " or " + std::to_string(hi);
        fail("'" + mnemonic + "' takes " + n + " operand" + (hi == 1 ? "" : "s") + ", not " +
             std::to_string(ops.size()));
    }

    static uint32_t reg(const Operand &op, const std::string &mnemonic) {
        if (op.kind != Operand::Reg) fail("'" + mnemonic + "' operand must be an integer register");
        return static_cast<uint32_t>(op.reg);
    }

    static uint32_t freg(const Operand &op, FpW w, const std::string &mnemonic) {
        if (op.kind != Operand::FReg) fail("'" + mnemonic + "' operand must be a floating-point register");
        uint32_t n = static_cast<uint32_t>(op.reg);
        if (w == FpW::D && (n & 1u) != 0) fail("'" + mnemonic + "' needs an even (double) register, not %f" + std::to_string(n));
        if (w == FpW::Q && (n & 3u) != 0) {
            fail("'" + mnemonic + "' needs a quad register (a multiple of 4), not %f" + std::to_string(n));
        }
        return n;
    }

    // The i/rs2/simm13 low 14 bits for a register or a signed 13-bit immediate (a constant, or
    // `%lo(expr)`), the encoding instruction starting at offset_.
    uint32_t regOrImm(const Operand &op, const std::string &mnemonic) {
        if (op.kind == Operand::Reg) return static_cast<uint32_t>(op.reg);
        if (op.kind != Operand::Value) fail("'" + mnemonic + "' operand must be a register or a constant");
        return (1u << 13) | simm13(op, mnemonic);
    }

    uint32_t simm13(const Operand &op, const std::string &mnemonic) {
        if (op.hilo == Operand::Lo) return hiLoField(op, offset_);
        if (op.hilo == Operand::Hi) fail("%hi(...) only fits sethi's 22-bit field; use %lo(...) here");
        if (!isConstant(op.expr)) {
            fail("'" + mnemonic + "' immediate must be a constant; use %lo(symbol) for an address's low 10 bits");
        }
        int64_t v = constantIn(valueOf(op.expr), -4096, 4095, "'" + mnemonic + "' immediate");
        return static_cast<uint32_t>(v) & 0x1FFFu;
    }

    // An address operand (`[rs1+rs2]`, `[rs1+simm13]`, `[simm13]`), returned as rs1<<14 | low14.
    // `bracketed` says which form the instruction takes; jmpl/rett/flush/call write it bare.
    uint32_t address(const Operand &op, bool bracketed, const std::string &mnemonic) {
        if (bracketed && !(op.kind == Operand::Addr && op.bracketed)) {
            fail("'" + mnemonic + "' needs a memory operand '[address]'");
        }
        if (!bracketed && op.bracketed) fail("'" + mnemonic + "' takes an address without brackets");
        if (op.kind == Operand::Reg) return static_cast<uint32_t>(op.reg) << 14;
        if (op.kind == Operand::Value) return (1u << 13) | simm13(op, mnemonic);
        if (op.kind != Operand::Addr) fail("'" + mnemonic + "' needs an address operand");
        uint32_t rs1 = op.rs1 < 0 ? 0 : static_cast<uint32_t>(op.rs1);
        if (op.rs2 >= 0) return (rs1 << 14) | static_cast<uint32_t>(op.rs2);
        if (op.expr.empty() && op.hilo == Operand::NoHiLo) return rs1 << 14;
        return (rs1 << 14) | (1u << 13) | simm13(op, mnemonic);
    }

    // `[regaddr]` for an alternate-space access: [rs1] or [rs1+rs2] only (i = 0).
    uint32_t regAddress(const Operand &op, const std::string &mnemonic) {
        if (!(op.kind == Operand::Addr && op.bracketed)) fail("'" + mnemonic + "' needs a memory operand '[address]'");
        if (op.rs1 < 0 || !op.expr.empty() || op.hilo != Operand::NoHiLo) {
            fail("'" + mnemonic + "' address must be [reg] or [reg+reg]: an alternate-space access has no "
                 "immediate offset");
        }
        return (static_cast<uint32_t>(op.rs1) << 14) | static_cast<uint32_t>(op.rs2 < 0 ? 0 : op.rs2);
    }

    uint32_t asiField(const Operand &op) {
        return static_cast<uint32_t>(constantIn(op, 0, 255, "address space identifier")) << 5;
    }

    // A Bicc/FBfcc 22-bit word displacement from this instruction to `target`.
    uint32_t branchDisp22(const Operand &target, const std::string &mnemonic) {
        if (target.kind != Operand::Value || target.hilo != Operand::NoHiLo || isConstantNumber(target)) {
            fail("'" + mnemonic + "' target must be a label");
        }
        std::string externalName;
        bool shift = false;
        uint32_t addr = evalExpr(target.expr, &externalName, &shift);
        if (stage_ == 1) return 0;
        if (!externalName.empty()) {
            fail("'" + mnemonic + "' target '" + externalName + "' must be defined in the same object");
        }
        int64_t delta = static_cast<int64_t>(addr) - static_cast<int64_t>(here());
        if (delta % 4 != 0) fail("'" + mnemonic + "' target isn't word-aligned");
        int64_t words = delta / 4;
        if (words < -(1 << 21) || words >= (1 << 21)) fail("'" + mnemonic + "' target out of 22-bit branch range");
        return static_cast<uint32_t>(words) & 0x3FFFFFu;
    }

    bool isConstantNumber(const Operand &op) const {
        for (const auto &s : op.expr) {
            if (s.kind == SylKind::Symbol) return false;
            if (s.kind == SylKind::Group) return false;
        }
        return true;
    }

    // CALL's 30-bit word displacement. A label in this object needs no relocation; a symbol in
    // another object gets a kSparcRelocCall, with any constant offset kept in the field.
    void encodeCall(const Operand &target) {
        if (target.kind == Operand::Reg || target.kind == Operand::Addr) {
            // `call address`: the manual's synthetic `jmpl address,%o7`.
            emit32(fmt3(2, 15, 0x38, 0, 0) | address(target, false, "call"));
            return;
        }
        if (target.kind != Operand::Value || target.hilo != Operand::NoHiLo || isConstantNumber(target)) {
            fail("'call' target must be a label or a register address");
        }
        std::string externalName;
        uint32_t addr = evalExpr(target.expr, &externalName);
        if (stage_ == 2 && (addr & 3u) != 0) fail("'call' target isn't word-aligned");
        if (stage_ == 2 && !externalName.empty()) {
            relocations_.push_back({offset_, externalName, kSparcRelocCall});
            emit32((1u << 30) | ((addr >> 2) & 0x3FFFFFFFu));
            return;
        }
        uint32_t rel = addr - here();
        emit32((1u << 30) | ((rel >> 2) & 0x3FFFFFFFu));
    }

    // In an object file, the linker patches sethi's %hi field using the low 10 bits of the
    // instruction 4 bytes later, so `sethi %hi(sym)` must be followed directly by an instruction
    // taking `%lo(sym)` of the same expression.
    void requireLoPair(const Operand &hiOp, const Line *next) {
        if (!allowExternal_ || isConstant(hiOp.expr)) return;
        bool ok = next != nullptr && next->kind == Line::Instr && next->labels.empty();
        if (ok) {
            ok = false;
            for (const auto &o : next->operands) {
                if (o.hilo == Operand::Lo && sameExpr(o.expr, hiOp.expr)) ok = true;
            }
        }
        if (!ok) {
            fail("in an object file, 'sethi %hi(symbol)' must be immediately followed by an instruction using "
                 "%lo(symbol) of the same symbol (or use 'set')");
        }
    }

    static bool sameExpr(const std::vector<Syllable> &a, const std::vector<Syllable> &b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); i++) {
            if (a[i].sign != b[i].sign || a[i].kind != b[i].kind || a[i].text != b[i].text) return false;
            if (a[i].kind == SylKind::Group && !sameExpr(a[i].group, b[i].group)) return false;
        }
        return true;
    }

    void encodeSethi(const Operand &imm, uint32_t rd) {
        uint32_t imm22;
        if (imm.hilo == Operand::Hi) {
            imm22 = hiLoField(imm, offset_);
        } else if (imm.hilo == Operand::Lo) {
            fail("'sethi' takes %hi(...) or a 22-bit constant, not %lo(...)");
        } else {
            if (imm.kind != Operand::Value) fail("'sethi' takes %hi(...) or a 22-bit constant");
            if (!isConstant(imm.expr)) fail("'sethi' takes %hi(symbol) for an address, not a bare symbol");
            imm22 = static_cast<uint32_t>(constantIn(imm, 0, 0x3FFFFF, "'sethi' constant"));
        }
        emit32((rd << 25) | (0b100u << 22) | imm22);
    }

    // `set value,rd` per the manual's Table A-1: `sethi` alone when the low 13 bits are zero,
    // `or %g0,value,rd` when the value fits a signed 13-bit immediate, else sethi+or (always
    // for an address).
    static bool setSethiOnly(int64_t v) { return (static_cast<uint32_t>(v) & 0x1FFFu) == 0; }
    static bool setOrOnly(int64_t v) { return v >= -4096 && v <= 4095; }

    int setWords(const std::vector<Operand> &ops) {
        if (ops.size() != 2 || ops[0].kind != Operand::Value || ops[0].hilo != Operand::NoHiLo) return 2;
        if (!isConstantNumber(ops[0])) return 2;
        int64_t v = signedValue(ops[0].expr);
        return setSethiOnly(v) || setOrOnly(v) ? 1 : 2;
    }

    void encodeSet(const std::vector<Operand> &ops) {
        arity(ops, 2, 2, "set");
        uint32_t rd = reg(ops[1], "set");
        const Operand &v = ops[0];
        if (v.kind != Operand::Value || v.hilo != Operand::NoHiLo) fail("'set' takes a constant or an address");
        if (isConstantNumber(v)) {
            int64_t n = constantIn(v, -2147483648ll, 4294967295ll, "'set' value");
            uint32_t u = static_cast<uint32_t>(n);
            if (setSethiOnly(n)) {
                emit32((rd << 25) | (0b100u << 22) | (u >> 10));
            } else if (setOrOnly(n)) {
                emit32(fmt3(2, rd, 0x02, 0, (1u << 13) | (u & 0x1FFFu)));
            } else {
                emit32((rd << 25) | (0b100u << 22) | (u >> 10));
                emit32(fmt3(2, rd, 0x02, rd, (1u << 13) | (u & 0x3FFu)));
            }
            return;
        }
        Operand hi = v, lo = v;
        hi.hilo = Operand::Hi;
        lo.hilo = Operand::Lo;
        emit32((rd << 25) | (0b100u << 22) | hiLoField(hi, offset_));
        emit32(fmt3(2, rd, 0x02, rd, (1u << 13) | hiLoField(lo, offset_)));
    }

    static uint32_t stateOp3(const Operand &op, bool write, const std::string &mnemonic, uint32_t *field) {
        if (op.kind != Operand::Spec) fail("'" + mnemonic + "' needs a state register (%y, %psr, %wim, %tbr, %asrN)");
        *field = 0;
        switch (op.special) {
            case Special::Y: return write ? 0x30 : 0x28;
            case Special::Psr: return write ? 0x31 : 0x29;
            case Special::Wim: return write ? 0x32 : 0x2A;
            case Special::Tbr: return write ? 0x33 : 0x2B;
            case Special::Asr:
                if (op.asr < 16) {
                    fail("%asr" + std::to_string(op.asr) + " is reserved; only %asr16-%asr31 are available");
                }
                *field = static_cast<uint32_t>(op.asr);
                return write ? 0x30 : 0x28;
            default:
                fail("'" + mnemonic + "' can't access a floating-point state register; use ld/st for %fsr");
        }
    }

    // `rd state,rd` (RDY/RDASR/RDPSR/RDWIM/RDTBR).
    void encodeRead(const Operand &src, const Operand &dst, const std::string &mnemonic) {
        uint32_t asr = 0;
        uint32_t op3 = stateOp3(src, false, mnemonic, &asr);
        emit32(fmt3(2, reg(dst, mnemonic), op3, asr, 0));
    }

    // `wr rs1,reg_or_imm,state` (WRY/WRASR/WRPSR/WRWIM/WRTBR): the state register gets rs1 XOR
    // operand 2. Delayed: the new value may not be visible to the next three instructions.
    void encodeWrite(uint32_t rs1, const Operand &src2, const Operand &dst, const std::string &mnemonic) {
        uint32_t asr = 0;
        uint32_t op3 = stateOp3(dst, true, mnemonic, &asr);
        emit32(fmt3(2, asr, op3, rs1, regOrImm(src2, mnemonic)));
    }

    // Software trap number: rs1, rs1+rs2, rs1+imm7, or imm7 (0..127).
    uint32_t trapNumber(const Operand &op, const std::string &mnemonic) {
        if (op.kind == Operand::Reg) return static_cast<uint32_t>(op.reg) << 14;
        if (op.bracketed) fail("'" + mnemonic + "' takes a trap number without brackets");
        uint32_t rs1 = 0;
        std::vector<Syllable> expr;
        if (op.kind == Operand::Addr) {
            rs1 = static_cast<uint32_t>(op.rs1);
            if (op.rs2 >= 0) return (rs1 << 14) | static_cast<uint32_t>(op.rs2);
        } else if (op.kind != Operand::Value) {
            fail("'" + mnemonic + "' needs a software trap number");
        }
        if (op.hilo != Operand::NoHiLo) fail("'" + mnemonic + "' trap number can't be a %hi/%lo operand");
        int64_t n = constantIn(valueOf(op.expr), 0, 127, "software trap number");
        return (rs1 << 14) | (1u << 13) | static_cast<uint32_t>(n);
    }

    // --- synthetic instructions and the codegen dialect ---------------------
    bool encodeSynthetic(const Line &line) {
        const std::string &mn = line.mnemonic;
        const std::vector<Operand> &ops = line.operands;
        if (mn == "nop") {
            arity(ops, 0, 0, mn);
            emit32(0b100u << 22);
            return true;
        }
        if (mn == "set") {
            encodeSet(ops);
            return true;
        }
        if (mn == "cmp") {
            arity(ops, 2, 2, mn);
            emit32(fmt3(2, 0, 0x14, reg(ops[0], mn), regOrImm(ops[1], mn)));
            return true;
        }
        if (mn == "tst") {
            arity(ops, 1, 1, mn);
            emit32(fmt3(2, 0, 0x12, 0, reg(ops[0], mn)));
            return true;
        }
        if (mn == "jmp") {
            arity(ops, 1, 1, mn);
            emit32(fmt3(2, 0, 0x38, 0, 0) | address(ops[0], false, mn));
            return true;
        }
        if (mn == "ret" || mn == "retl") {
            arity(ops, 0, 0, mn);
            emit32(fmt3(2, 0, 0x38, mn == "ret" ? 31 : 15, (1u << 13) | 8u));
            return true;
        }
        if (mn == "not") {
            arity(ops, 1, 2, mn);
            uint32_t rs1 = reg(ops[0], mn), rd = reg(ops.back(), mn);
            emit32(fmt3(2, rd, 0x07, rs1, 0));
            return true;
        }
        if (mn == "neg") {
            arity(ops, 1, 2, mn);
            uint32_t rs2 = reg(ops[0], mn), rd = reg(ops.back(), mn);
            emit32(fmt3(2, rd, 0x04, 0, rs2));
            return true;
        }
        if (mn == "inc" || mn == "inccc" || mn == "dec" || mn == "deccc") {
            arity(ops, 1, 2, mn);
            uint32_t rd = reg(ops.back(), mn);
            uint32_t imm = ops.size() == 2 ? (1u << 13) | simm13(ops[0], mn) : (1u << 13) | 1u;
            if (ops.size() == 2 && ops[0].kind != Operand::Value) fail("'" + mn + "' increment must be a constant");
            uint32_t op3 = mn == "inc" ? 0x00 : mn == "inccc" ? 0x10 : mn == "dec" ? 0x04 : 0x14;
            emit32(fmt3(2, rd, op3, rd, imm));
            return true;
        }
        if (mn == "btst") {
            arity(ops, 2, 2, mn);
            emit32(fmt3(2, 0, 0x11, reg(ops[1], mn), regOrImm(ops[0], mn)));
            return true;
        }
        if (mn == "bset" || mn == "bclr" || mn == "btog") {
            arity(ops, 2, 2, mn);
            uint32_t rd = reg(ops[1], mn);
            uint32_t op3 = mn == "bset" ? 0x02 : mn == "bclr" ? 0x05 : 0x03;
            emit32(fmt3(2, rd, op3, rd, regOrImm(ops[0], mn)));
            return true;
        }
        if (mn == "clr" || mn == "clrb" || mn == "clrh") {
            arity(ops, 1, 1, mn);
            if (mn == "clr" && ops[0].kind == Operand::Reg) {
                emit32(fmt3(2, reg(ops[0], mn), 0x02, 0, 0));
                return true;
            }
            uint32_t op3 = mn == "clr" ? 0x04 : mn == "clrb" ? 0x05 : 0x06;
            emit32(fmt3(3, 0, op3, 0, 0) | address(ops[0], true, mn));
            return true;
        }
        if (mn == "mov") {
            arity(ops, 2, 2, mn);
            if (ops[0].kind == Operand::Spec) {
                encodeRead(ops[0], ops[1], mn);
            } else if (ops[1].kind == Operand::Spec) {
                encodeWrite(0, ops[0], ops[1], mn);
            } else {
                emit32(fmt3(2, reg(ops[1], mn), 0x02, 0, regOrImm(ops[0], mn)));
            }
            return true;
        }
        // The codegen's load/store spelling: `ldind base,rd[,disp]` is `ld [base+disp],rd`;
        // `stind base,rd[,disp]` is `st rd,[base+disp]`.
        static const std::unordered_map<std::string, uint8_t> dialect = {
            {"ldind", 0x00},  {"ldindb", 0x01}, {"ldindsb", 0x09}, {"ldindh", 0x02},
            {"ldindsh", 0x0A}, {"stind", 0x04}, {"stindb", 0x05},  {"stindh", 0x06},
        };
        if (auto it = dialect.find(mn); it != dialect.end()) {
            arity(ops, 2, 3, mn);
            uint32_t base = reg(ops[0], mn), rd = reg(ops[1], mn);
            uint32_t disp = ops.size() > 2 ? static_cast<uint32_t>(constantIn(ops[2], -4096, 4095, "displacement")) & 0x1FFFu : 0;
            emit32(fmt3(3, rd, it->second, base, (1u << 13) | disp));
            return true;
        }
        return false;
    }

    void encodeInstr(const Line &line, const Line *next) {
        const std::string &mn = line.mnemonic;
        const std::vector<Operand> &ops = line.operands;
        if (encodeSynthetic(line)) return;
        if (mn == "sethi") {
            arity(ops, 2, 2, mn);
            requireLoPair(ops[0], next);
            encodeSethi(ops[0], reg(ops[1], mn));
            return;
        }
        if (mn == "unimp") {
            arity(ops, 0, 1, mn);
            uint32_t c = ops.empty() ? 0 : static_cast<uint32_t>(constantIn(ops[0], 0, 0x3FFFFF, "'unimp' constant"));
            emit32(c);
            return;
        }
        if (mn == "call") {
            arity(ops, 1, 1, mn);
            encodeCall(ops[0]);
            return;
        }
        if (mn == "jmpl") {
            arity(ops, 2, 2, mn);
            uint32_t rd = reg(ops[1], mn);
            emit32(fmt3(2, rd, 0x38, 0, 0) | address(ops[0], false, mn));
            return;
        }
        if (mn == "rett" || mn == "flush") {
            arity(ops, 1, 1, mn);
            emit32(fmt3(2, 0, mn == "rett" ? 0x39 : 0x3B, 0, 0) | address(ops[0], false, mn));
            return;
        }
        if (mn == "stbar") {
            arity(ops, 0, 0, mn);
            emit32(fmt3(2, 0, 0x28, 15, 0));
            return;
        }
        if (mn == "rd") {
            arity(ops, 2, 2, mn);
            encodeRead(ops[0], ops[1], mn);
            return;
        }
        if (mn == "wr") {
            arity(ops, 3, 3, mn);
            encodeWrite(reg(ops[0], mn), ops[1], ops[2], mn);
            return;
        }
        auto it = instrTable().find(mn);
        if (it == instrTable().end()) fail("unknown instruction '" + mn + "'");
        const InstrSpec &spec = it->second;
        switch (spec.shape) {
            case Shape::Alu: {
                arity(ops, 3, 3, mn);
                uint32_t rs1 = reg(ops[0], mn), rd = reg(ops[2], mn);
                emit32(fmt3(2, rd, spec.op3, rs1, regOrImm(ops[1], mn)));
                return;
            }
            case Shape::Shift: {
                arity(ops, 3, 3, mn);
                uint32_t rs1 = reg(ops[0], mn), rd = reg(ops[2], mn);
                uint32_t low;
                if (ops[1].kind == Operand::Reg) {
                    low = static_cast<uint32_t>(ops[1].reg);
                } else {
                    low = (1u << 13) | static_cast<uint32_t>(constantIn(ops[1], 0, 31, "shift count"));
                }
                emit32(fmt3(2, rd, spec.op3, rs1, low));
                return;
            }
            case Shape::SaveRestore: {
                if (ops.empty()) {
                    emit32(fmt3(2, 0, spec.op3, 0, 0));
                    return;
                }
                arity(ops, 3, 3, mn);
                uint32_t rs1 = reg(ops[0], mn), rd = reg(ops[2], mn);
                emit32(fmt3(2, rd, spec.op3, rs1, regOrImm(ops[1], mn)));
                return;
            }
            case Shape::Load: {
                arity(ops, 2, 2, mn);
                uint32_t addr = address(ops[0], true, mn);
                uint32_t op3 = spec.op3, rd;
                if (ops[1].kind == Operand::FReg && (mn == "ld" || mn == "ldd")) {
                    op3 = mn == "ld" ? 0x20 : 0x23;
                    rd = freg(ops[1], mn == "ld" ? FpW::S : FpW::D, mn);
                } else if (ops[1].kind == Operand::Spec && mn == "ld" && ops[1].special == Special::Fsr) {
                    op3 = 0x21;
                    rd = 0;
                } else {
                    rd = reg(ops[1], mn);
                    if (spec.evenRd && (rd & 1u) != 0) fail("'" + mn + "' needs an even-numbered register pair");
                }
                emit32(fmt3(3, rd, op3, 0, 0) | addr);
                return;
            }
            case Shape::LoadAlt: {
                arity(ops, 3, 3, mn);
                uint32_t addr = regAddress(ops[0], mn) | asiField(ops[1]);
                uint32_t rd = reg(ops[2], mn);
                if (spec.evenRd && (rd & 1u) != 0) fail("'" + mn + "' needs an even-numbered register pair");
                emit32(fmt3(3, rd, spec.op3, 0, 0) | addr);
                return;
            }
            case Shape::Store: {
                arity(ops, 2, 2, mn);
                uint32_t addr = address(ops[1], true, mn);
                uint32_t op3 = spec.op3, rd;
                if (ops[0].kind == Operand::FReg && (mn == "st" || mn == "std")) {
                    op3 = mn == "st" ? 0x24 : 0x27;
                    rd = freg(ops[0], mn == "st" ? FpW::S : FpW::D, mn);
                } else if (ops[0].kind == Operand::Spec && mn == "st" && ops[0].special == Special::Fsr) {
                    op3 = 0x25;
                    rd = 0;
                } else if (ops[0].kind == Operand::Spec && mn == "std" && ops[0].special == Special::Fq) {
                    op3 = 0x26;
                    rd = 0;
                } else {
                    rd = reg(ops[0], mn);
                    if (spec.evenRd && (rd & 1u) != 0) fail("'" + mn + "' needs an even-numbered register pair");
                }
                emit32(fmt3(3, rd, op3, 0, 0) | addr);
                return;
            }
            case Shape::StoreAlt: {
                arity(ops, 3, 3, mn);
                uint32_t rd = reg(ops[0], mn);
                if (spec.evenRd && (rd & 1u) != 0) fail("'" + mn + "' needs an even-numbered register pair");
                uint32_t addr = regAddress(ops[1], mn) | asiField(ops[2]);
                emit32(fmt3(3, rd, spec.op3, 0, 0) | addr);
                return;
            }
            case Shape::Branch:
            case Shape::FBranch: {
                arity(ops, 1, 1, mn);
                uint32_t op2 = spec.shape == Shape::Branch ? 0b010u : 0b110u;
                uint32_t a = line.annul ? 1u : 0u;
                emit32((a << 29) | (static_cast<uint32_t>(spec.code) << 25) | (op2 << 22) | branchDisp22(ops[0], mn));
                return;
            }
            case Shape::Trap: {
                arity(ops, 1, 1, mn);
                emit32(fmt3(2, spec.code, spec.op3, 0, 0) | trapNumber(ops[0], mn));
                return;
            }
            case Shape::FpUnary: {
                arity(ops, 2, 2, mn);
                uint32_t rs2 = freg(ops[0], spec.rs2, mn), rd = freg(ops[1], spec.rd, mn);
                emit32(fmt3(2, rd, spec.op3, 0, (static_cast<uint32_t>(spec.code) << 5) | rs2));
                return;
            }
            case Shape::FpBinary: {
                arity(ops, 3, 3, mn);
                uint32_t rs1 = freg(ops[0], spec.rs1, mn), rs2 = freg(ops[1], spec.rs2, mn);
                uint32_t rd = freg(ops[2], spec.rd, mn);
                emit32(fmt3(2, rd, spec.op3, rs1, (static_cast<uint32_t>(spec.code) << 5) | rs2));
                return;
            }
            case Shape::FpCompare: {
                arity(ops, 2, 2, mn);
                uint32_t rs1 = freg(ops[0], spec.rs1, mn), rs2 = freg(ops[1], spec.rs2, mn);
                emit32(fmt3(2, 0, spec.op3, rs1, (static_cast<uint32_t>(spec.code) << 5) | rs2));
                return;
            }
        }
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::unordered_set<std::string> definedThisPass_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::string prevTransfer_;  // the transfer whose delay slot the next instruction occupies
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kSparcCoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    for (const auto &kv : a.labels()) {
        if (a.equates().count(kv.first)) continue;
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

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the codegen
// collects; names carry a "fn_"/"g_" prefix that's stripped here.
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

std::string assembleSparc(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleSparcDebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleSparcObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
