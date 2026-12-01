#include "PowerPCAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <tuple>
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
    explicit AsmError(const std::string &m) : std::runtime_error("PowerPCAssembler: " + m), msg(m) {}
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

// Gpr/Fpr/Crf: a bare register name. Based: `d(rA)` or `(rA)` (expr holds d, empty for the
// latter). Imm: an expression with no symbol in it. Mem: an expression naming a symbol.
struct Operand {
    enum Kind { Gpr, Fpr, Crf, Based, Imm, Mem } kind = Imm;
    int reg = -1;
    std::vector<Syllable> expr;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, Dh, Dw, Instr, DebugLine, AsmLine } kind = None;
    int debugLine = 0;  // DebugLine, AsmLine
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate (1)/Org (1)/Db/Dh/Dw (N)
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

// `prefix` followed by a decimal number with no leading zero: that number, else -1.
int numberedName(const std::string &lower, const std::string &prefix) {
    if (lower.size() <= prefix.size() || lower.compare(0, prefix.size(), prefix) != 0) return -1;
    std::string digits = lower.substr(prefix.size());
    if (digits.size() > 3 || (digits.size() > 1 && digits[0] == '0')) return -1;
    for (char c : digits) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return -1;
    }
    return std::stoi(digits);
}

// r0-r31, plus the codegen's names: sp (r1), t0-t6 (r3-r9), fp (r31).
int gprNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> aliases = {
        {"sp", 1}, {"t0", 3}, {"t1", 4}, {"t2", 5}, {"t3", 6}, {"t4", 7}, {"t5", 8}, {"t6", 9}, {"fp", 31},
    };
    if (auto it = aliases.find(lower); it != aliases.end()) return it->second;
    return numberedName(lower, "r");
}

bool isConstant(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Symbol) return false;
        if (s.kind == SylKind::Group && !isConstant(s.group)) return false;
    }
    return true;
}

// A bare symbol naming a register; throws on a register-shaped name out of range ("r32").
bool registerOperand(const Syllable &syl, Operand *op) {
    if (syl.sign != 0 || syl.kind != SylKind::Symbol) return false;
    std::string lower = toLower(syl.text);
    int n = gprNumber(lower);
    if (n >= 0) {
        if (n > 31) fail("unknown register '" + syl.text + "'");
        op->kind = Operand::Gpr;
        op->reg = n;
        return true;
    }
    if (lower.rfind("cr", 0) == 0 && (n = numberedName(lower, "cr")) >= 0) {
        if (n > 7) fail("unknown register '" + syl.text + "'");
        op->kind = Operand::Crf;
        op->reg = n;
        return true;
    }
    if ((n = numberedName(lower, "f")) >= 0) {
        if (n > 31) fail("unknown register '" + syl.text + "'");
        op->kind = Operand::Fpr;
        op->reg = n;
        return true;
    }
    return false;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed operands aren't PowerPC syntax - write a memory operand as d(rA)");
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;
    if (syls.size() == 1 && registerOperand(syls[0], &op)) return op;
    const Syllable &last = syls.back();
    if (last.kind == SylKind::Group && last.sign == 0 && last.group.size() == 1) {
        Operand base;
        if (registerOperand(last.group[0], &base)) {
            if (base.kind != Operand::Gpr) fail("the base register of a d(rA) operand must be a general-purpose register");
            op.kind = Operand::Based;
            op.reg = base.reg;
            op.expr.assign(syls.begin(), syls.end() - 1);
            return op;
        }
    }
    op.kind = isConstant(syls) ? Operand::Imm : Operand::Mem;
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

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        for (const auto &lbl : line.labels) line.text += (line.text.empty() ? "" : " ") + lbl + ":";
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
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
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

    line.kind = Line::Instr;
    line.mnemonic = mnemonic;
    for (auto *op : instr->operand()) line.operands.push_back(buildOperand(op));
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

// --- Instruction tables (PowerPC Microprocessor Family: The Programming Environments for 32-Bit
// Microprocessors, MPCFPE32B, chapter 8 and appendix A; simplified mnemonics from appendix F) ---

enum class Shape {
    DAB,        // rD,rA,rB (XO-form arithmetic, mulhw)
    DA,         // rD,rA (addme/addze/neg/subfme/subfze)
    DASimm,     // rD,rA,SIMM (aux 1: also 0..65535, as addis)
    ASUimm,     // rA,rS,UIMM (ori also takes a symbol's low half)
    ASB,        // rA,rS,rB
    AS,         // rA,rS
    Srawi,      // rA,rS,SH
    Rlwinm,     // rA,rS,SH,MB,ME
    Rlwnm,      // rA,rS,rB,MB,ME
    Cmp,        // crfD,L,rA,rB
    Cmpi,       // crfD,L,rA,imm (aux 1: unsigned)
    CmpW,       // [crfD,]rA,rB
    CmpWi,      // [crfD,]rA,imm (aux 1: unsigned)
    Tw,         // TO,rA,rB
    Twi,        // TO,rA,SIMM
    TwCond,     // rA,rB with TO = aux
    TwCondI,    // rA,SIMM with TO = aux
    Fixed,      // no operands
    LoadStoreD, // reg,d(rA) (aux: kLs* flags)
    LoadStoreX, // reg,rA,rB (aux: kLs* flags)
    Cache,      // rA,rB
    Lswi,       // rD,rA,NB (aux: kLsLoad for lswi)
    RB,         // rB
    Mfspr,      // rD,SPR
    Mtspr,      // SPR,rS
    MfFixed,    // rD with SPR/TBR = aux
    MtFixed,    // rS with SPR = aux
    Mftb,       // rD[,TBR]
    D,          // rD
    S,          // rS
    Mtcrf,      // FXM,rS
    Mcrf,       // crfD,crfS
    Crf,        // crfD
    Mfsr,       // rD,SR
    Mtsr,       // SR,rS
    Mfsrin,     // rD,rB
    Mtsrin,     // rS,rB
    CrLogic,    // crbD,crbA,crbB
    CrOne,      // crbD (crset/crclr: crbD,crbD,crbD)
    CrTwo,      // crbD,crbA (crmove/crnot: crbD,crbA,crbA)
    BranchI,    // target (AA/LK in the word)
    Bc,         // BO,BI,target
    BcReg,      // BO,BI (bclr/bcctr)
    BCond,      // [crfS,]target, BO = aux, CR bit = aux2
    BCondReg,   // [crfS], BO = aux, CR bit = aux2
    BCtr,       // target, BO = aux (bdnz/bdz)
    BCtrReg,    // no operands, BO = aux (bdnzlr/bdzlr)
    BBit,       // BI,target, BO = aux
    BBitReg,    // BI, BO = aux
    FDAB,       // frD,frA,frB
    FDAC,       // frD,frA,frC
    FDACB,      // frD,frA,frC,frB
    FDB,        // frD,frB
    FCmp,       // crfD,frA,frB
    FD,         // frD
    Mtfsb,      // crbD
    Mtfsf,      // FM,frB
    Mtfsfi,     // crfD,IMM
    Li,         // rD,SIMM
    Lis,        // rD,SIMM or rD,symbol (high half)
    La,         // rD,d(rA)
    Mr,         // rA,rS (or rA,rS,rS; nor for 'not')
    Sub,        // rD,rA,rB as subf rD,rB,rA
    SubImm,     // rD,rA,value as addi-family rD,rA,-value
    ShiftImm,   // rA,rS,n (aux: kRot* kind)
    BitField,   // rA,rS,n,b (aux: kRot* kind)
    Rotlw,      // rA,rS,rB
    DialectWord,// base,reg[,disp] (ldind/stind family; aux: opcode)
};

// LoadStoreD/LoadStoreX/Lswi flags.
constexpr int kLsUpdate = 1;  // rA is written back: rA != 0, and for a load rA != rD
constexpr int kLsFpr = 2;     // the data register is an FPR
constexpr int kLsLoad = 4;
constexpr int kLsMultiple = 8;  // lmw/stmw (lmw: rA must not be in rD..r31)

enum RotKind { kSlwi, kSrwi, kRotlwi, kRotrwi, kClrlwi, kClrrwi, kExtlwi, kExtrwi, kInslwi, kInsrwi, kClrlslwi };

struct InstrSpec {
    Shape shape;
    uint32_t word;
    int aux = 0;
    int aux2 = 0;
};

using InstrTable = std::unordered_map<std::string, InstrSpec>;

constexpr uint32_t op(uint32_t opcd) { return opcd << 26; }
constexpr uint32_t xop(uint32_t opcd, uint32_t xo) { return (opcd << 26) | (xo << 1); }

const InstrTable &instrTable() {
    static const InstrTable table = [] {
        InstrTable t;
        // mnemonic, mnemonic. (Rc=1), and with OE: mnemonico, mnemonico.
        auto withRc = [&](const std::string &mn, InstrSpec s) {
            t[mn] = s;
            s.word |= 1u;
            t[mn + "."] = s;
        };
        auto withOeRc = [&](const std::string &mn, InstrSpec s) {
            withRc(mn, s);
            s.word |= 0x400u;
            withRc(mn + "o", s);
        };

        // Integer arithmetic (XO-form).
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"add", 266}, {"addc", 10}, {"adde", 138}, {"divw", 491}, {"divwu", 459}, {"mullw", 235},
                 {"subf", 40}, {"subfc", 8}, {"subfe", 136}}) {
            withOeRc(mn, {Shape::DAB, xop(31, xo)});
        }
        withRc("mulhw", {Shape::DAB, xop(31, 75)});
        withRc("mulhwu", {Shape::DAB, xop(31, 11)});
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"addme", 234}, {"addze", 202}, {"neg", 104}, {"subfme", 232}, {"subfze", 200}}) {
            withOeRc(mn, {Shape::DA, xop(31, xo)});
        }
        t["addi"] = {Shape::DASimm, op(14)};
        t["addis"] = {Shape::DASimm, op(15), 1};
        t["addic"] = {Shape::DASimm, op(12)};
        t["addic."] = {Shape::DASimm, op(13)};
        t["mulli"] = {Shape::DASimm, op(7)};
        t["subfic"] = {Shape::DASimm, op(8)};

        // Integer logical, shift and rotate.
        t["andi."] = {Shape::ASUimm, op(28)};
        t["andis."] = {Shape::ASUimm, op(29)};
        t["ori"] = {Shape::ASUimm, op(24)};
        t["oris"] = {Shape::ASUimm, op(25)};
        t["xori"] = {Shape::ASUimm, op(26)};
        t["xoris"] = {Shape::ASUimm, op(27)};
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"and", 28}, {"andc", 60}, {"eqv", 284}, {"nand", 476}, {"nor", 124}, {"or", 444},
                 {"orc", 412}, {"xor", 316}, {"slw", 24}, {"sraw", 792}, {"srw", 536}}) {
            withRc(mn, {Shape::ASB, xop(31, xo)});
        }
        withRc("cntlzw", {Shape::AS, xop(31, 26)});
        withRc("extsb", {Shape::AS, xop(31, 954)});
        withRc("extsh", {Shape::AS, xop(31, 922)});
        withRc("srawi", {Shape::Srawi, xop(31, 824)});
        withRc("rlwinm", {Shape::Rlwinm, op(21)});
        withRc("rlwimi", {Shape::Rlwinm, op(20)});
        withRc("rlwnm", {Shape::Rlwnm, op(23)});

        // Compare and trap.
        t["cmp"] = {Shape::Cmp, xop(31, 0)};
        t["cmpl"] = {Shape::Cmp, xop(31, 32)};
        t["cmpi"] = {Shape::Cmpi, op(11)};
        t["cmpli"] = {Shape::Cmpi, op(10), 1};
        t["cmpw"] = {Shape::CmpW, xop(31, 0)};
        t["cmplw"] = {Shape::CmpW, xop(31, 32)};
        t["cmpwi"] = {Shape::CmpWi, op(11)};
        t["cmplwi"] = {Shape::CmpWi, op(10), 1};
        t["tw"] = {Shape::Tw, xop(31, 4)};
        t["twi"] = {Shape::Twi, op(3)};
        t["trap"] = {Shape::Fixed, xop(31, 4) | (31u << 21)};
        for (const auto &[cond, to] : std::vector<std::pair<std::string, int>>{
                 {"lt", 16}, {"le", 20}, {"eq", 4}, {"ge", 12}, {"gt", 8}, {"nl", 12}, {"ne", 24}, {"ng", 20},
                 {"llt", 2}, {"lle", 6}, {"lge", 5}, {"lgt", 1}, {"lnl", 5}, {"lng", 6}}) {
            t["tw" + cond] = {Shape::TwCond, xop(31, 4), to};
            t["tw" + cond + "i"] = {Shape::TwCondI, op(3), to};
        }

        // Loads and stores.
        for (const auto &[mn, opcd, flags] : std::vector<std::tuple<std::string, uint32_t, int>>{
                 {"lbz", 34, kLsLoad}, {"lbzu", 35, kLsLoad | kLsUpdate}, {"lhz", 40, kLsLoad},
                 {"lhzu", 41, kLsLoad | kLsUpdate}, {"lha", 42, kLsLoad}, {"lhau", 43, kLsLoad | kLsUpdate},
                 {"lwz", 32, kLsLoad}, {"lwzu", 33, kLsLoad | kLsUpdate}, {"stb", 38, 0}, {"stbu", 39, kLsUpdate},
                 {"sth", 44, 0}, {"sthu", 45, kLsUpdate}, {"stw", 36, 0}, {"stwu", 37, kLsUpdate},
                 {"lmw", 46, kLsLoad | kLsMultiple}, {"stmw", 47, kLsMultiple},
                 {"lfs", 48, kLsLoad | kLsFpr}, {"lfsu", 49, kLsLoad | kLsFpr | kLsUpdate},
                 {"lfd", 50, kLsLoad | kLsFpr}, {"lfdu", 51, kLsLoad | kLsFpr | kLsUpdate},
                 {"stfs", 52, kLsFpr}, {"stfsu", 53, kLsFpr | kLsUpdate}, {"stfd", 54, kLsFpr},
                 {"stfdu", 55, kLsFpr | kLsUpdate}}) {
            t[mn] = {Shape::LoadStoreD, op(opcd), flags};
        }
        for (const auto &[mn, xo, flags] : std::vector<std::tuple<std::string, uint32_t, int>>{
                 {"lbzx", 87, kLsLoad}, {"lbzux", 119, kLsLoad | kLsUpdate}, {"lhzx", 279, kLsLoad},
                 {"lhzux", 311, kLsLoad | kLsUpdate}, {"lhax", 343, kLsLoad}, {"lhaux", 375, kLsLoad | kLsUpdate},
                 {"lwzx", 23, kLsLoad}, {"lwzux", 55, kLsLoad | kLsUpdate}, {"stbx", 215, 0},
                 {"stbux", 247, kLsUpdate}, {"sthx", 407, 0}, {"sthux", 439, kLsUpdate}, {"stwx", 151, 0},
                 {"stwux", 183, kLsUpdate}, {"lhbrx", 790, kLsLoad}, {"lwbrx", 534, kLsLoad}, {"sthbrx", 918, 0},
                 {"stwbrx", 662, 0}, {"lwarx", 20, kLsLoad}, {"lswx", 533, kLsLoad}, {"stswx", 661, 0},
                 {"eciwx", 310, kLsLoad}, {"ecowx", 438, 0},
                 {"lfsx", 535, kLsLoad | kLsFpr}, {"lfsux", 567, kLsLoad | kLsFpr | kLsUpdate},
                 {"lfdx", 599, kLsLoad | kLsFpr}, {"lfdux", 631, kLsLoad | kLsFpr | kLsUpdate},
                 {"stfsx", 663, kLsFpr}, {"stfsux", 695, kLsFpr | kLsUpdate}, {"stfdx", 727, kLsFpr},
                 {"stfdux", 759, kLsFpr | kLsUpdate}, {"stfiwx", 983, kLsFpr}}) {
            t[mn] = {Shape::LoadStoreX, xop(31, xo), flags};
        }
        t["stwcx."] = {Shape::LoadStoreX, xop(31, 150) | 1u, 0};
        t["lswi"] = {Shape::Lswi, xop(31, 597), kLsLoad};
        t["stswi"] = {Shape::Lswi, xop(31, 725), 0};

        // Cache management, synchronization and system.
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"dcba", 758}, {"dcbf", 86}, {"dcbi", 470}, {"dcbst", 54}, {"dcbt", 278}, {"dcbtst", 246},
                 {"dcbz", 1014}, {"icbi", 982}}) {
            t[mn] = {Shape::Cache, xop(31, xo)};
        }
        t["sync"] = {Shape::Fixed, xop(31, 598)};
        t["eieio"] = {Shape::Fixed, xop(31, 854)};
        t["isync"] = {Shape::Fixed, xop(19, 150)};
        t["rfi"] = {Shape::Fixed, xop(19, 50)};
        t["sc"] = {Shape::Fixed, op(17) | 2u};
        t["tlbsync"] = {Shape::Fixed, xop(31, 566)};
        t["tlbia"] = {Shape::Fixed, xop(31, 370)};
        t["tlbie"] = {Shape::RB, xop(31, 306)};
        t["nop"] = {Shape::Fixed, op(24)};

        // Special-purpose, condition, machine-state and segment registers.
        t["mfspr"] = {Shape::Mfspr, xop(31, 339)};
        t["mtspr"] = {Shape::Mtspr, xop(31, 467)};
        for (const auto &[name, spr] : std::vector<std::pair<std::string, int>>{{"xer", 1}, {"lr", 8}, {"ctr", 9}}) {
            t["mf" + name] = {Shape::MfFixed, xop(31, 339), spr};
            t["mt" + name] = {Shape::MtFixed, xop(31, 467), spr};
        }
        t["mftb"] = {Shape::Mftb, xop(31, 371)};
        t["mftbu"] = {Shape::MfFixed, xop(31, 371), 269};
        t["mfcr"] = {Shape::D, xop(31, 19)};
        t["mfmsr"] = {Shape::D, xop(31, 83)};
        t["mtmsr"] = {Shape::S, xop(31, 146)};
        t["mtcrf"] = {Shape::Mtcrf, xop(31, 144)};
        t["mtcr"] = {Shape::S, xop(31, 144) | (0xFFu << 12)};
        t["mcrf"] = {Shape::Mcrf, xop(19, 0)};
        t["mcrxr"] = {Shape::Crf, xop(31, 512)};
        t["mfsr"] = {Shape::Mfsr, xop(31, 595)};
        t["mtsr"] = {Shape::Mtsr, xop(31, 210)};
        t["mfsrin"] = {Shape::Mfsrin, xop(31, 659)};
        t["mtsrin"] = {Shape::Mtsrin, xop(31, 242)};

        // Condition register logical.
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"crand", 257}, {"crandc", 129}, {"creqv", 289}, {"crnand", 225}, {"crnor", 33}, {"cror", 449},
                 {"crorc", 417}, {"crxor", 193}}) {
            t[mn] = {Shape::CrLogic, xop(19, xo)};
        }
        t["crset"] = {Shape::CrOne, xop(19, 289)};
        t["crclr"] = {Shape::CrOne, xop(19, 193)};
        t["crmove"] = {Shape::CrTwo, xop(19, 449)};
        t["crnot"] = {Shape::CrTwo, xop(19, 33)};

        // Branches: a = absolute (AA), l = link (LK).
        auto withAaLk = [&](const std::string &mn, InstrSpec s) {
            t[mn] = s;
            t[mn + "l"] = {s.shape, s.word | 1u, s.aux, s.aux2};
            t[mn + "a"] = {s.shape, s.word | 2u, s.aux, s.aux2};
            t[mn + "la"] = {s.shape, s.word | 3u, s.aux, s.aux2};
        };
        auto withLk = [&](const std::string &mn, InstrSpec s) {
            t[mn] = s;
            t[mn + "l"] = {s.shape, s.word | 1u, s.aux, s.aux2};
        };
        withAaLk("b", {Shape::BranchI, op(18)});
        withAaLk("bc", {Shape::Bc, op(16)});
        withLk("bclr", {Shape::BcReg, xop(19, 16)});
        withLk("bcctr", {Shape::BcReg, xop(19, 528)});
        withLk("blr", {Shape::Fixed, xop(19, 16) | (20u << 21)});
        withLk("bctr", {Shape::Fixed, xop(19, 528) | (20u << 21)});
        for (const auto &[cond, bo, bit] : std::vector<std::tuple<std::string, int, int>>{
                 {"lt", 12, 0}, {"le", 4, 1}, {"eq", 12, 2}, {"ge", 4, 0}, {"gt", 12, 1}, {"nl", 4, 0},
                 {"ne", 4, 2}, {"ng", 4, 1}, {"so", 12, 3}, {"ns", 4, 3}, {"un", 12, 3}, {"nu", 4, 3}}) {
            withAaLk("b" + cond, {Shape::BCond, op(16), bo, bit});
            withLk("b" + cond + "lr", {Shape::BCondReg, xop(19, 16), bo, bit});
            withLk("b" + cond + "ctr", {Shape::BCondReg, xop(19, 528), bo, bit});
        }
        withAaLk("bdnz", {Shape::BCtr, op(16), 16});
        withAaLk("bdz", {Shape::BCtr, op(16), 18});
        withLk("bdnzlr", {Shape::BCtrReg, xop(19, 16), 16});
        withLk("bdzlr", {Shape::BCtrReg, xop(19, 16), 18});
        for (const auto &[mn, bo] : std::vector<std::pair<std::string, int>>{
                 {"bt", 12}, {"bf", 4}, {"bdnzt", 8}, {"bdnzf", 0}, {"bdzt", 10}, {"bdzf", 2}}) {
            withAaLk(mn, {Shape::BBit, op(16), bo});
            withLk(mn + "lr", {Shape::BBitReg, xop(19, 16), bo});
        }
        withLk("btctr", {Shape::BBitReg, xop(19, 528), 12});
        withLk("bfctr", {Shape::BBitReg, xop(19, 528), 4});

        // Floating point.
        for (const auto &[mn, opcd, xo] : std::vector<std::tuple<std::string, uint32_t, uint32_t>>{
                 {"fadd", 63, 21}, {"fadds", 59, 21}, {"fsub", 63, 20}, {"fsubs", 59, 20}, {"fdiv", 63, 18},
                 {"fdivs", 59, 18}}) {
            withRc(mn, {Shape::FDAB, op(opcd) | (xo << 1)});
        }
        withRc("fmul", {Shape::FDAC, op(63) | (25u << 1)});
        withRc("fmuls", {Shape::FDAC, op(59) | (25u << 1)});
        for (const auto &[mn, xo] : std::vector<std::pair<std::string, uint32_t>>{
                 {"fmadd", 29}, {"fmsub", 28}, {"fnmadd", 31}, {"fnmsub", 30}}) {
            withRc(mn, {Shape::FDACB, op(63) | (xo << 1)});
            withRc(mn + "s", {Shape::FDACB, op(59) | (xo << 1)});
        }
        withRc("fsel", {Shape::FDACB, op(63) | (23u << 1)});
        for (const auto &[mn, opcd, xo] : std::vector<std::tuple<std::string, uint32_t, uint32_t>>{
                 {"fabs", 63, 264 << 1}, {"fmr", 63, 72 << 1}, {"fnabs", 63, 136 << 1}, {"fneg", 63, 40 << 1},
                 {"frsp", 63, 12 << 1}, {"fctiw", 63, 14 << 1}, {"fctiwz", 63, 15 << 1}, {"fsqrt", 63, 22 << 1},
                 {"fsqrts", 59, 22 << 1}, {"fres", 59, 24 << 1}, {"frsqrte", 63, 26 << 1}}) {
            withRc(mn, {Shape::FDB, op(opcd) | xo});
        }
        t["fcmpu"] = {Shape::FCmp, xop(63, 0)};
        t["fcmpo"] = {Shape::FCmp, xop(63, 32)};
        withRc("mffs", {Shape::FD, xop(63, 583)});
        t["mcrfs"] = {Shape::Mcrf, xop(63, 64)};
        withRc("mtfsb0", {Shape::Mtfsb, xop(63, 70)});
        withRc("mtfsb1", {Shape::Mtfsb, xop(63, 38)});
        withRc("mtfsf", {Shape::Mtfsf, xop(63, 711)});
        withRc("mtfsfi", {Shape::Mtfsfi, xop(63, 134)});

        // Simplified mnemonics.
        t["li"] = {Shape::Li, op(14)};
        t["lis"] = {Shape::Lis, op(15)};
        t["la"] = {Shape::La, op(14)};
        withRc("mr", {Shape::Mr, xop(31, 444)});
        withRc("not", {Shape::Mr, xop(31, 124)});
        withOeRc("sub", {Shape::Sub, xop(31, 40)});
        withOeRc("subc", {Shape::Sub, xop(31, 8)});
        t["subi"] = {Shape::SubImm, op(14)};
        t["subis"] = {Shape::SubImm, op(15)};
        t["subic"] = {Shape::SubImm, op(12)};
        t["subic."] = {Shape::SubImm, op(13)};
        for (const auto &[mn, kind] : std::vector<std::pair<std::string, int>>{
                 {"slwi", kSlwi}, {"srwi", kSrwi}, {"rotlwi", kRotlwi}, {"rotrwi", kRotrwi}, {"clrlwi", kClrlwi},
                 {"clrrwi", kClrrwi}}) {
            withRc(mn, {Shape::ShiftImm, op(21), kind});
        }
        withRc("extlwi", {Shape::BitField, op(21), kExtlwi});
        withRc("extrwi", {Shape::BitField, op(21), kExtrwi});
        withRc("inslwi", {Shape::BitField, op(20), kInslwi});
        withRc("insrwi", {Shape::BitField, op(20), kInsrwi});
        withRc("clrlslwi", {Shape::BitField, op(21), kClrlslwi});
        withRc("rotlw", {Shape::Rotlw, op(23)});

        // This backend's own spellings of lwz/stw/lbz/lha/lhz/stb/sth (base register first).
        for (const auto &[mn, opcd] : std::vector<std::pair<std::string, int>>{
                 {"ldind", 32}, {"ldindd", 32}, {"stind", 36}, {"stindd", 36}, {"ldindb", 34}, {"ldindh", 42},
                 {"ldindhu", 40}, {"stindb", 38}, {"stindh", 44}}) {
            t[mn] = {Shape::DialectWord, op(static_cast<uint32_t>(opcd)), opcd};
        }
        return t;
    }();
    return table;
}

// Real PowerPC mnemonics this target deliberately doesn't implement, with the reason.
const std::unordered_map<std::string, std::string> &outOfScope() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        for (const char *m :
             {"ld", "ldu", "ldx", "ldux", "lwa", "lwax", "lwaux", "std", "stdu", "stdx", "stdux", "ldarx", "stdcx.",
              "mulld", "mulldo", "mulhd", "mulhdu", "divd", "divdu", "divdo", "divduo", "extsw", "cntlzd", "sld",
              "srd", "srad", "sradi", "rldicl", "rldicr", "rldic", "rldimi", "rldcl", "rldcr", "cmpd", "cmpdi",
              "cmpld", "cmpldi", "td", "tdi", "fcfid", "fctid", "fctidz", "mtmsrd", "rfid", "slbie", "slbia",
              "slbmte", "slbmfee", "sldi", "srdi", "rotldi", "clrldi", "extldi", "extrdi"}) {
            std::string s = m;
            t[s] = "is a 64-bit PowerPC instruction, and the powerpc target is 32-bit";
            if (s.back() != '.') t[s + "."] = t[s];
        }
        for (const char *m : {"lvx", "stvx", "lvxl", "stvxl", "vaddubm", "vadduwm", "vand", "vor", "vxor", "vperm",
                              "mtvscr", "mfvscr", "dss", "dssall", "dst", "dstt"}) {
            t[m] = "is an AltiVec instruction, which the 32-bit PowerPC architecture doesn't include";
        }
        for (const char *m : {"isel", "popcntb", "popcntw", "cmpb", "mfocrf", "mtocrf", "lwsync", "ptesync",
                              "prtyw", "ldbrx", "stdbrx", "wait", "mbar", "msync", "wrtee", "wrteei", "rfci"}) {
            t[m] = "is from a later Power ISA or Book E, not the 32-bit PowerPC architecture";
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
    const std::unordered_set<std::string> &equates() const { return equates_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs recorded from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        offset_ = 0;
        orgBase_ = 0;
        pendingHi_ = -1;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line, e.msg));
            }
        }
        if (pendingHi_ >= 0) fail("'lis' with an address must be immediately followed by its 'ori'");
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            if (stage_ == 1 && labels_.count(lbl)) fail("duplicate label '" + lbl + "'");
            labels_[lbl] = orgBase_ + offset_;
        }
        if (line.kind == Line::None || line.kind == Line::DebugLine) {
            if (line.kind == Line::DebugLine && stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
            return;
        }
        if (pendingHi_ >= 0 && !(line.kind == Line::Instr && line.mnemonic == "ori")) {
            fail("'lis' with an address must be immediately followed by its 'ori'");
        }
        switch (line.kind) {
            case Line::Equate:
                labels_[line.equateName] = static_cast<uint32_t>(evalExpr(line.exprList.at(0)));
                equates_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = static_cast<uint32_t>(evalExpr(line.exprList.at(0)));
                return;
            case Line::Dw:
                // A symbol here relocates as a plain additive 32-bit word.
                for (const auto &e : line.exprList) {
                    std::string externalName;
                    bool needsBaseShift = false;
                    uint32_t v = static_cast<uint32_t>(evalExpr(e, &externalName, &needsBaseShift));
                    if (stage_ == 2 && allowExternal_) {
                        if (needsBaseShift) relocations_.push_back({offset_, "..", kPowerPCRelocAbs32});
                        if (!externalName.empty()) relocations_.push_back({offset_, externalName, kPowerPCRelocAbs32});
                    }
                    emit32(v);
                }
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(constExpr(e, "'db' value")));
                return;
            case Line::Dh:
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(constExpr(e, "'dh' value")));
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            default:
                return;
        }
    }

    // externalName/needsBaseShift report an address reference that needs a relocation in object
    // mode: a symbol not defined here, or a label (not an equate) defined here.
    int64_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                     bool *needsBaseShift = nullptr) {
        int64_t total = 0;
        for (const auto &syl : syls) {
            int64_t v = resolveSyllable(syl, externalName, needsBaseShift);
            total = syl.sign == '-' ? total - v : total + v;
        }
        return total;
    }

    int64_t resolveSyllable(const Syllable &syl, std::string *externalName, bool *needsBaseShift) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group, externalName, needsBaseShift);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            try {
                uint64_t v = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X') ? std::stoull(t.substr(2), nullptr, 16)
                                                                                         : std::stoull(t);
                if (v > 0xFFFFFFFFull) fail("number " + t + " doesn't fit in 32 bits");
                return static_cast<int64_t>(v);
            } catch (const std::out_of_range &) {
                fail("number " + t + " doesn't fit in 32 bits");
            }
        }
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (!equates_.count(syl.text) && needsBaseShift) *needsBaseShift = true;
            return it->second;
        }
        if (stage_ == 2) {
            if (allowExternal_ && externalName) {
                if (!externalName->empty()) fail("an expression can reference at most one external symbol");
                *externalName = syl.text;
                return 0;
            }
            fail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    // A value that must be known at assembly time: numbers and equates only.
    int64_t constExpr(const std::vector<Syllable> &syls, const std::string &what) {
        std::string externalName;
        bool needsBaseShift = false;
        int64_t v = evalExpr(syls, &externalName, &needsBaseShift);
        if (needsBaseShift || !externalName.empty()) fail(what + " needs a numeric constant, not an address");
        if (stage_ == 2) {
            for (const auto &s : syls) checkNoUndefined(s);
        }
        return v;
    }

    void checkNoUndefined(const Syllable &s) {
        if (s.kind == SylKind::Group) {
            for (const auto &g : s.group) checkNoUndefined(g);
        } else if (s.kind == SylKind::Symbol && !labels_.count(s.text)) {
            fail("undefined symbol '" + s.text + "'");
        }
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

    // --- operand helpers ------------------------------------------------
    static void requireCount(const std::string &mn, const std::vector<Operand> &ops, size_t n) {
        if (ops.size() != n) {
            fail("'" + mn + "' takes " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", not " +
                 std::to_string(ops.size()));
        }
    }

    static uint32_t gpr(const Operand &o, const std::string &mn) {
        if (o.kind != Operand::Gpr) fail("'" + mn + "' operand must be a general-purpose register (r0-r31)");
        return static_cast<uint32_t>(o.reg);
    }
    static uint32_t fpr(const Operand &o, const std::string &mn) {
        if (o.kind != Operand::Fpr) fail("'" + mn + "' operand must be a floating-point register (f0-f31)");
        return static_cast<uint32_t>(o.reg);
    }
    static uint32_t crf(const Operand &o, const std::string &mn) {
        if (o.kind != Operand::Crf) fail("'" + mn + "' operand must be a condition register field (cr0-cr7)");
        return static_cast<uint32_t>(o.reg);
    }

    int64_t value(const Operand &o, const std::string &mn, const std::string &what) {
        if (o.kind == Operand::Gpr || o.kind == Operand::Fpr || o.kind == Operand::Crf) {
            fail("'" + mn + "' " + what + " must be a constant, not a register");
        }
        if (o.kind == Operand::Based) fail("'" + mn + "' " + what + " must be a constant, not a memory operand");
        return constExpr(o.expr, "'" + mn + "' " + what);
    }

    uint32_t field(const Operand &o, const std::string &mn, const std::string &what, int64_t lo, int64_t hi) {
        int64_t v = value(o, mn, what);
        if (v < lo || v > hi) {
            fail("'" + mn + "' " + what + " " + std::to_string(v) + " out of " + std::to_string(lo) + ".." +
                 std::to_string(hi));
        }
        return static_cast<uint32_t>(v);
    }

    uint32_t simm(const Operand &o, const std::string &mn, bool alsoUnsigned = false) {
        return field(o, mn, "immediate", -32768, alsoUnsigned ? 65535 : 32767) & 0xFFFFu;
    }
    uint32_t uimm(const Operand &o, const std::string &mn) { return field(o, mn, "immediate", 0, 65535); }
    uint32_t five(const Operand &o, const std::string &mn, const std::string &what) {
        return field(o, mn, what, 0, 31);
    }

    // d(rA): returns rA and puts the 16-bit displacement in *disp.
    uint32_t based(const Operand &o, const std::string &mn, uint32_t *disp) {
        if (o.kind != Operand::Based) fail("'" + mn + "' needs a memory operand d(rA)");
        int64_t d = o.expr.empty() ? 0 : constExpr(o.expr, "'" + mn + "' displacement");
        if (d < -32768 || d > 32767) fail("'" + mn + "' displacement " + std::to_string(d) + " out of -32768..32767");
        *disp = static_cast<uint32_t>(d) & 0xFFFFu;
        return static_cast<uint32_t>(o.reg);
    }

    static uint32_t D(uint32_t r) { return r << 21; }
    static uint32_t A(uint32_t r) { return r << 16; }
    static uint32_t B(uint32_t r) { return r << 11; }
    static uint32_t C(uint32_t r) { return r << 6; }

    static uint32_t rlw(uint32_t word, uint32_t ra, uint32_t rs, uint32_t sh, uint32_t mb, uint32_t me) {
        return word | D(rs) | A(ra) | B(sh & 31u) | (mb << 6) | (me << 1);
    }

    static void rejectHint(const Operand &o, const std::string &mn) {
        if (!o.expr.empty() && o.expr[0].sign != 0 && o.kind == Operand::Mem) {
            fail("'" + mn + "': branch prediction hints ('+'/'-' suffixes) aren't supported");
        }
    }

    // A branch target: the PC-relative displacement (or absolute address, with `absolute`) that
    // goes in the instruction. A relative target must be a label; an `I`-form branch to another
    // object gets a relocation (with its addend left in the field), while a conditional one must
    // be in this file.
    int64_t branchTarget(const Operand &o, const std::string &mn, bool absolute, bool conditional) {
        rejectHint(o, mn);
        if (o.kind != Operand::Imm && o.kind != Operand::Mem) fail("'" + mn + "' target must be a label");
        std::string externalName;
        bool needsBaseShift = false;
        int64_t target = evalExpr(o.expr, &externalName, &needsBaseShift);
        if (absolute) {
            if (allowExternal_ && (needsBaseShift || !externalName.empty())) {
                fail("'" + mn + "' is an absolute branch, which can't reach a relocatable label in an object file");
            }
            return target;
        }
        if (o.kind != Operand::Mem) fail("'" + mn + "' target must be a label, not a number");
        if (!externalName.empty()) {
            if (conditional) fail("'" + mn + "' target '" + externalName + "' must be defined in the same file");
            relocations_.push_back({offset_, externalName, kPowerPCRelocBranch});
            return target;
        }
        return target - static_cast<int64_t>(orgBase_ + offset_);
    }

    void emitBc(uint32_t word, uint32_t bo, uint32_t bi, const Operand &target, const std::string &mn) {
        bool absolute = (word & 2u) != 0;
        int64_t d = branchTarget(target, mn, absolute, true);
        if (stage_ == 2) {
            if (d % 4 != 0) fail("'" + mn + "' target isn't word-aligned");
            if (d < -32768 || d > 32767) {
                fail(std::string("'") + mn + "' target out of " +
                     (absolute ? "the absolute 16-bit range" : "16-bit branch range"));
            }
        }
        emit32(word | D(bo) | A(bi) | (static_cast<uint32_t>(d) & 0xFFFCu));
    }

    // The optional leading crN of a simplified conditional branch / compare.
    size_t crfPrefix(const std::vector<Operand> &ops, uint32_t *field) {
        *field = 0;
        if (!ops.empty() && ops[0].kind == Operand::Crf) {
            *field = static_cast<uint32_t>(ops[0].reg);
            return 1;
        }
        return 0;
    }

    void encodeInstr(const std::string &mn, const std::vector<Operand> &ops) {
        const InstrTable &table = instrTable();
        auto it = table.find(mn);
        if (it == table.end()) {
            auto oos = outOfScope().find(mn);
            if (oos != outOfScope().end()) fail("'" + mn + "' " + oos->second);
            fail("unknown instruction '" + mn + "'");
        }
        const InstrSpec &s = it->second;
        uint32_t w = s.word;
        switch (s.shape) {
            case Shape::DAB:
                requireCount(mn, ops, 3);
                emit32(w | D(gpr(ops[0], mn)) | A(gpr(ops[1], mn)) | B(gpr(ops[2], mn)));
                return;
            case Shape::DA:
                requireCount(mn, ops, 2);
                emit32(w | D(gpr(ops[0], mn)) | A(gpr(ops[1], mn)));
                return;
            case Shape::DASimm:
                requireCount(mn, ops, 3);
                emit32(w | D(gpr(ops[0], mn)) | A(gpr(ops[1], mn)) | simm(ops[2], mn, s.aux == 1));
                return;
            case Shape::ASUimm: {
                requireCount(mn, ops, 3);
                uint32_t ra = gpr(ops[0], mn), rs = gpr(ops[1], mn);
                if (mn == "ori" && isAddress(ops[2])) {
                    emit32(w | D(rs) | A(ra) | addressHalf(ops[2], false, ra, rs));
                    return;
                }
                if (pendingHi_ >= 0) fail("'lis' with an address must be immediately followed by its 'ori'");
                emit32(w | D(rs) | A(ra) | uimm(ops[2], mn));
                return;
            }
            case Shape::ASB:
                requireCount(mn, ops, 3);
                emit32(w | A(gpr(ops[0], mn)) | D(gpr(ops[1], mn)) | B(gpr(ops[2], mn)));
                return;
            case Shape::AS:
                requireCount(mn, ops, 2);
                emit32(w | A(gpr(ops[0], mn)) | D(gpr(ops[1], mn)));
                return;
            case Shape::Srawi:
                requireCount(mn, ops, 3);
                emit32(w | A(gpr(ops[0], mn)) | D(gpr(ops[1], mn)) | B(five(ops[2], mn, "shift amount")));
                return;
            case Shape::Rlwinm:
                requireCount(mn, ops, 5);
                emit32(rlw(w, gpr(ops[0], mn), gpr(ops[1], mn), five(ops[2], mn, "shift amount"),
                           five(ops[3], mn, "mask begin"), five(ops[4], mn, "mask end")));
                return;
            case Shape::Rlwnm:
                requireCount(mn, ops, 5);
                emit32(w | A(gpr(ops[0], mn)) | D(gpr(ops[1], mn)) | B(gpr(ops[2], mn)) |
                       (five(ops[3], mn, "mask begin") << 6) | (five(ops[4], mn, "mask end") << 1));
                return;
            case Shape::Cmp:
            case Shape::Cmpi: {
                requireCount(mn, ops, 4);
                uint32_t cf = crf(ops[0], mn);
                if (field(ops[1], mn, "L field", 0, 1) != 0) {
                    fail("'" + mn + "' with L=1 is a 64-bit comparison, and the powerpc target is 32-bit");
                }
                uint32_t ra = gpr(ops[2], mn);
                uint32_t last = s.shape == Shape::Cmp ? B(gpr(ops[3], mn)) : (s.aux ? uimm(ops[3], mn) : simm(ops[3], mn));
                emit32(w | (cf << 23) | A(ra) | last);
                return;
            }
            case Shape::CmpW:
            case Shape::CmpWi: {
                uint32_t cf = 0;
                size_t i = crfPrefix(ops, &cf);
                requireCount(mn, std::vector<Operand>(ops.begin() + static_cast<long>(i), ops.end()), 2);
                uint32_t ra = gpr(ops[i], mn);
                uint32_t last = s.shape == Shape::CmpW ? B(gpr(ops[i + 1], mn))
                                                       : (s.aux ? uimm(ops[i + 1], mn) : simm(ops[i + 1], mn));
                emit32(w | (cf << 23) | A(ra) | last);
                return;
            }
            case Shape::Tw:
                requireCount(mn, ops, 3);
                emit32(w | D(five(ops[0], mn, "TO field")) | A(gpr(ops[1], mn)) | B(gpr(ops[2], mn)));
                return;
            case Shape::Twi:
                requireCount(mn, ops, 3);
                emit32(w | D(five(ops[0], mn, "TO field")) | A(gpr(ops[1], mn)) | simm(ops[2], mn));
                return;
            case Shape::TwCond:
                requireCount(mn, ops, 2);
                emit32(w | D(static_cast<uint32_t>(s.aux)) | A(gpr(ops[0], mn)) | B(gpr(ops[1], mn)));
                return;
            case Shape::TwCondI:
                requireCount(mn, ops, 2);
                emit32(w | D(static_cast<uint32_t>(s.aux)) | A(gpr(ops[0], mn)) | simm(ops[1], mn));
                return;
            case Shape::Fixed:
                requireCount(mn, ops, 0);
                emit32(w);
                return;
            case Shape::LoadStoreD: {
                requireCount(mn, ops, 2);
                uint32_t rt = (s.aux & kLsFpr) ? fpr(ops[0], mn) : gpr(ops[0], mn);
                uint32_t disp = 0;
                uint32_t ra = based(ops[1], mn, &disp);
                checkLoadStoreForm(mn, s.aux, rt, ra);
                emit32(w | D(rt) | A(ra) | disp);
                return;
            }
            case Shape::LoadStoreX: {
                requireCount(mn, ops, 3);
                uint32_t rt = (s.aux & kLsFpr) ? fpr(ops[0], mn) : gpr(ops[0], mn);
                uint32_t ra = gpr(ops[1], mn), rb = gpr(ops[2], mn);
                checkLoadStoreForm(mn, s.aux, rt, ra);
                if ((mn == "lswx") && (rt == ra || rt == rb)) {
                    fail("'lswx' with rD equal to rA or rB is an invalid form");
                }
                emit32(w | D(rt) | A(ra) | B(rb));
                return;
            }
            case Shape::Cache:
                requireCount(mn, ops, 2);
                emit32(w | A(gpr(ops[0], mn)) | B(gpr(ops[1], mn)));
                return;
            case Shape::Lswi: {
                requireCount(mn, ops, 3);
                uint32_t rt = gpr(ops[0], mn), ra = gpr(ops[1], mn);
                uint32_t nb = field(ops[2], mn, "byte count", 0, 31);
                if (s.aux & kLsLoad) {
                    // The registers loaded are rD, rD+1, ... (wrapping past r31), ceil(n/4) of them.
                    uint32_t n = nb == 0 ? 32 : nb;
                    uint32_t count = (n + 3) / 4;
                    for (uint32_t k = 0; k < count; k++) {
                        if ((rt + k) % 32 == ra) fail("'lswi' with rA in the range of registers loaded is an invalid form");
                    }
                }
                emit32(w | D(rt) | A(ra) | B(nb));
                return;
            }
            case Shape::RB:
                requireCount(mn, ops, 1);
                emit32(w | B(gpr(ops[0], mn)));
                return;
            case Shape::Mfspr:
                requireCount(mn, ops, 2);
                emit32(w | D(gpr(ops[0], mn)) | spr(field(ops[1], mn, "SPR number", 0, 1023)));
                return;
            case Shape::Mtspr:
                requireCount(mn, ops, 2);
                emit32(w | spr(field(ops[0], mn, "SPR number", 0, 1023)) | D(gpr(ops[1], mn)));
                return;
            case Shape::MfFixed:
                requireCount(mn, ops, 1);
                emit32(w | D(gpr(ops[0], mn)) | spr(static_cast<uint32_t>(s.aux)));
                return;
            case Shape::MtFixed:
                requireCount(mn, ops, 1);
                emit32(w | D(gpr(ops[0], mn)) | spr(static_cast<uint32_t>(s.aux)));
                return;
            case Shape::Mftb: {
                if (ops.size() != 1 && ops.size() != 2) fail("'mftb' takes 1 or 2 operands, not " + std::to_string(ops.size()));
                uint32_t tbr = 268;
                if (ops.size() == 2) {
                    tbr = field(ops[1], mn, "time base register", 268, 269);
                }
                emit32(w | D(gpr(ops[0], mn)) | spr(tbr));
                return;
            }
            case Shape::D:
            case Shape::S:
                requireCount(mn, ops, 1);
                emit32(w | D(gpr(ops[0], mn)));
                return;
            case Shape::Mtcrf:
                requireCount(mn, ops, 2);
                emit32(w | (field(ops[0], mn, "field mask", 0, 255) << 12) | D(gpr(ops[1], mn)));
                return;
            case Shape::Mcrf:
                requireCount(mn, ops, 2);
                emit32(w | (crf(ops[0], mn) << 23) | (crf(ops[1], mn) << 18));
                return;
            case Shape::Crf:
                requireCount(mn, ops, 1);
                emit32(w | (crf(ops[0], mn) << 23));
                return;
            case Shape::Mfsr:
                requireCount(mn, ops, 2);
                emit32(w | D(gpr(ops[0], mn)) | (field(ops[1], mn, "segment register", 0, 15) << 16));
                return;
            case Shape::Mtsr:
                requireCount(mn, ops, 2);
                emit32(w | (field(ops[0], mn, "segment register", 0, 15) << 16) | D(gpr(ops[1], mn)));
                return;
            case Shape::Mfsrin:
            case Shape::Mtsrin:
                requireCount(mn, ops, 2);
                emit32(w | D(gpr(ops[0], mn)) | B(gpr(ops[1], mn)));
                return;
            case Shape::CrLogic:
                requireCount(mn, ops, 3);
                emit32(w | D(five(ops[0], mn, "CR bit")) | A(five(ops[1], mn, "CR bit")) | B(five(ops[2], mn, "CR bit")));
                return;
            case Shape::CrOne: {
                requireCount(mn, ops, 1);
                uint32_t b = five(ops[0], mn, "CR bit");
                emit32(w | D(b) | A(b) | B(b));
                return;
            }
            case Shape::CrTwo: {
                requireCount(mn, ops, 2);
                uint32_t a = five(ops[1], mn, "CR bit");
                emit32(w | D(five(ops[0], mn, "CR bit")) | A(a) | B(a));
                return;
            }
            case Shape::BranchI: {
                requireCount(mn, ops, 1);
                bool absolute = (w & 2u) != 0;
                int64_t d = branchTarget(ops[0], mn, absolute, false);
                if (stage_ == 2) {
                    if (d % 4 != 0) fail("'" + mn + "' target isn't word-aligned");
                    if (d < -(1 << 25) || d >= (1 << 25)) {
                        fail(std::string("'") + mn + "' target out of " +
                             (absolute ? "the absolute 26-bit range" : "26-bit branch range"));
                    }
                }
                emit32(w | (static_cast<uint32_t>(d) & 0x03FFFFFCu));
                return;
            }
            case Shape::Bc:
                requireCount(mn, ops, 3);
                emitBc(w, five(ops[0], mn, "BO field"), five(ops[1], mn, "BI field"), ops[2], mn);
                return;
            case Shape::BcReg:
                requireCount(mn, ops, 2);
                emit32(w | D(five(ops[0], mn, "BO field")) | A(five(ops[1], mn, "BI field")));
                return;
            case Shape::BCond: {
                uint32_t cf = 0;
                size_t i = crfPrefix(ops, &cf);
                requireCount(mn, std::vector<Operand>(ops.begin() + static_cast<long>(i), ops.end()), 1);
                emitBc(w, static_cast<uint32_t>(s.aux), cf * 4 + static_cast<uint32_t>(s.aux2), ops[i], mn);
                return;
            }
            case Shape::BCondReg: {
                uint32_t cf = 0;
                size_t i = crfPrefix(ops, &cf);
                requireCount(mn, std::vector<Operand>(ops.begin() + static_cast<long>(i), ops.end()), 0);
                emit32(w | D(static_cast<uint32_t>(s.aux)) | A(cf * 4 + static_cast<uint32_t>(s.aux2)));
                return;
            }
            case Shape::BCtr:
                requireCount(mn, ops, 1);
                emitBc(w, static_cast<uint32_t>(s.aux), 0, ops[0], mn);
                return;
            case Shape::BCtrReg:
                requireCount(mn, ops, 0);
                emit32(w | D(static_cast<uint32_t>(s.aux)));
                return;
            case Shape::BBit:
                requireCount(mn, ops, 2);
                emitBc(w, static_cast<uint32_t>(s.aux), five(ops[0], mn, "BI field"), ops[1], mn);
                return;
            case Shape::BBitReg:
                requireCount(mn, ops, 1);
                emit32(w | D(static_cast<uint32_t>(s.aux)) | A(five(ops[0], mn, "BI field")));
                return;
            case Shape::FDAB:
                requireCount(mn, ops, 3);
                emit32(w | D(fpr(ops[0], mn)) | A(fpr(ops[1], mn)) | B(fpr(ops[2], mn)));
                return;
            case Shape::FDAC:
                requireCount(mn, ops, 3);
                emit32(w | D(fpr(ops[0], mn)) | A(fpr(ops[1], mn)) | C(fpr(ops[2], mn)));
                return;
            case Shape::FDACB:
                requireCount(mn, ops, 4);
                emit32(w | D(fpr(ops[0], mn)) | A(fpr(ops[1], mn)) | C(fpr(ops[2], mn)) | B(fpr(ops[3], mn)));
                return;
            case Shape::FDB:
                requireCount(mn, ops, 2);
                emit32(w | D(fpr(ops[0], mn)) | B(fpr(ops[1], mn)));
                return;
            case Shape::FCmp:
                requireCount(mn, ops, 3);
                emit32(w | (crf(ops[0], mn) << 23) | A(fpr(ops[1], mn)) | B(fpr(ops[2], mn)));
                return;
            case Shape::FD:
                requireCount(mn, ops, 1);
                emit32(w | D(fpr(ops[0], mn)));
                return;
            case Shape::Mtfsb:
                requireCount(mn, ops, 1);
                emit32(w | D(five(ops[0], mn, "FPSCR bit")));
                return;
            case Shape::Mtfsf:
                requireCount(mn, ops, 2);
                emit32(w | (field(ops[0], mn, "field mask", 0, 255) << 17) | B(fpr(ops[1], mn)));
                return;
            case Shape::Mtfsfi:
                requireCount(mn, ops, 2);
                emit32(w | (crf(ops[0], mn) << 23) | (field(ops[1], mn, "immediate", 0, 15) << 12));
                return;
            case Shape::Li:
                requireCount(mn, ops, 2);
                emit32(w | D(gpr(ops[0], mn)) | simm(ops[1], mn));
                return;
            case Shape::Lis: {
                requireCount(mn, ops, 2);
                uint32_t rt = gpr(ops[0], mn);
                if (isAddress(ops[1])) {
                    emit32(w | D(rt) | addressHalf(ops[1], true, rt, rt));
                    return;
                }
                emit32(w | D(rt) | simm(ops[1], mn, true));
                return;
            }
            case Shape::La: {
                requireCount(mn, ops, 2);
                uint32_t disp = 0;
                uint32_t ra = based(ops[1], mn, &disp);
                emit32(w | D(gpr(ops[0], mn)) | A(ra) | disp);
                return;
            }
            case Shape::Mr: {
                requireCount(mn, ops, 2);
                uint32_t rs = gpr(ops[1], mn);
                emit32(w | A(gpr(ops[0], mn)) | D(rs) | B(rs));
                return;
            }
            case Shape::Sub:
                requireCount(mn, ops, 3);
                emit32(w | D(gpr(ops[0], mn)) | A(gpr(ops[2], mn)) | B(gpr(ops[1], mn)));
                return;
            case Shape::SubImm: {
                requireCount(mn, ops, 3);
                int64_t v = -value(ops[2], mn, "immediate");
                if (v < -32768 || v > 32767) {
                    fail("'" + mn + "' immediate " + std::to_string(-v) + " out of -32767..32768");
                }
                emit32(w | D(gpr(ops[0], mn)) | A(gpr(ops[1], mn)) | (static_cast<uint32_t>(v) & 0xFFFFu));
                return;
            }
            case Shape::ShiftImm: {
                requireCount(mn, ops, 3);
                uint32_t ra = gpr(ops[0], mn), rs = gpr(ops[1], mn);
                uint32_t n = field(ops[2], mn, "bit count", 0, 31);
                switch (s.aux) {
                    case kSlwi: emit32(rlw(w, ra, rs, n, 0, 31 - n)); return;
                    case kSrwi: emit32(rlw(w, ra, rs, 32 - n, n, 31)); return;
                    case kRotlwi: emit32(rlw(w, ra, rs, n, 0, 31)); return;
                    case kRotrwi: emit32(rlw(w, ra, rs, 32 - n, 0, 31)); return;
                    case kClrlwi: emit32(rlw(w, ra, rs, 0, n, 31)); return;
                    default: emit32(rlw(w, ra, rs, 0, 0, 31 - n)); return;  // kClrrwi
                }
            }
            case Shape::BitField: {
                requireCount(mn, ops, 4);
                uint32_t ra = gpr(ops[0], mn), rs = gpr(ops[1], mn);
                if (s.aux == kClrlslwi) {
                    uint32_t b = field(ops[2], mn, "bit position", 0, 31);
                    uint32_t n = field(ops[3], mn, "shift amount", 0, 31);
                    if (n > b) fail("'" + mn + "' shift amount " + std::to_string(n) + " exceeds bit position " + std::to_string(b));
                    emit32(rlw(w, ra, rs, n, b - n, 31 - n));
                    return;
                }
                uint32_t n = field(ops[2], mn, "field width", 1, 32);
                uint32_t b = field(ops[3], mn, "bit position", 0, 31);
                if (b + n > 32) fail("'" + mn + "' field " + std::to_string(b) + "+" + std::to_string(n) + " runs past bit 31");
                switch (s.aux) {
                    case kExtlwi: emit32(rlw(w, ra, rs, b, 0, n - 1)); return;
                    case kExtrwi: emit32(rlw(w, ra, rs, b + n, 32 - n, 31)); return;
                    case kInslwi: emit32(rlw(w, ra, rs, 32 - b, b, b + n - 1)); return;
                    default: emit32(rlw(w, ra, rs, 32 - (b + n), b, b + n - 1)); return;  // kInsrwi
                }
            }
            case Shape::Rotlw:
                requireCount(mn, ops, 3);
                emit32(w | A(gpr(ops[0], mn)) | D(gpr(ops[1], mn)) | B(gpr(ops[2], mn)) | (31u << 1));
                return;
            case Shape::DialectWord: {
                // ldind/ldindd base,reg[,disp]: the codegen's base-register-first spelling.
                bool optionalDisp = mn != "ldind" && mn != "stind";
                if (ops.size() != 2 && !(optionalDisp && ops.size() == 3)) {
                    fail("'" + mn + "' takes " + (optionalDisp ? "2 or 3" : std::string("2")) + " operands, not " +
                         std::to_string(ops.size()));
                }
                uint32_t ra = gpr(ops[0], mn), rt = gpr(ops[1], mn);
                uint32_t disp = ops.size() == 3 ? simm(ops[2], mn) : 0;
                emit32(w | D(rt) | A(ra) | disp);
                return;
            }
        }
    }

    // An expression naming a label (or an undefined symbol), as opposed to numbers and equates.
    bool isAddress(const Operand &o) const {
        if (o.kind != Operand::Mem) return false;
        return namesLabel(o.expr);
    }
    bool namesLabel(const std::vector<Syllable> &syls) const {
        for (const auto &s : syls) {
            if (s.kind == SylKind::Group && namesLabel(s.group)) return true;
            if (s.kind == SylKind::Symbol && !equates_.count(s.text)) return true;
        }
        return false;
    }

    static uint32_t spr(uint32_t n) { return ((n & 0x1Fu) << 16) | ((n >> 5) << 11); }

    void checkLoadStoreForm(const std::string &mn, int flags, uint32_t rt, uint32_t ra) {
        if (flags & kLsUpdate) {
            if (ra == 0) fail("'" + mn + "' with rA = r0 is an invalid form");
            if ((flags & kLsLoad) && !(flags & kLsFpr) && ra == rt) fail("'" + mn + "' with rA = rD is an invalid form");
        }
        if ((flags & kLsMultiple) && (flags & kLsLoad) && ra >= rt) {
            fail("'" + mn + "' with rA in the range of registers loaded is an invalid form");
        }
    }

    // The upper (`lis`) or lower (`ori`) 16 bits of an address. In an object file the two must be
    // adjacent (the linker's Hi patch reads the Lo half at +4 to carry into the upper half), and
    // each gets a relocation: against ".." for a label in this file, or the symbol itself.
    uint32_t addressHalf(const Operand &o, bool hi, uint32_t rt, uint32_t rs) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t full = static_cast<uint32_t>(evalExpr(o.expr, &externalName, &needsBaseShift));
        bool relocatable = allowExternal_ && (needsBaseShift || !externalName.empty());
        if (stage_ == 2 && allowExternal_) {
            if (hi) {
                if (relocatable) pendingHi_ = static_cast<int>(rt);
            } else {
                if (relocatable && (pendingHi_ < 0 || static_cast<uint32_t>(pendingHi_) != rt || rs != rt)) {
                    fail("'ori' with an address must directly follow the 'lis' of the same address and register");
                }
                pendingHi_ = -1;
            }
            uint16_t kind = hi ? kPowerPCRelocHi : kPowerPCRelocLo;
            if (needsBaseShift) relocations_.push_back({offset_, "..", kind});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kind});
        }
        return hi ? (full >> 16) & 0xFFFFu : full & 0xFFFFu;
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int pendingHi_ = -1;  // object mode: the register of a relocated `lis` still awaiting its `ori`
    int stage_ = 1;
    bool allowExternal_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kPowerPCCoffMachine;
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

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the codegen's
// debugSymbols_ collects.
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

std::string assemblePowerPC(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assemblePowerPCDebugMap(const std::string &asmText, const std::string &sourcePath,
                                    const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assemblePowerPCObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
