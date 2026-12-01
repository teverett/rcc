#include "AlphaAssembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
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
    explicit AsmError(const std::string &m) : std::runtime_error("AlphaAssembler: " + m), msg(m) {}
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

// Reg/FReg: a bare integer or floating-point register. Based: `disp(rb)` or `(rb)` (expr empty
// for the latter). Imm: a purely numeric expression. Mem: an expression naming a symbol.
struct Operand {
    enum Kind { Reg, FReg, Based, Imm, Mem } kind = Imm;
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

// `$n` (0..31) or the calling-standard software names.
int intRegNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = {
        {"v0", 0},  {"t0", 1},  {"t1", 2},  {"t2", 3},  {"t3", 4},  {"t4", 5},   {"t5", 6},  {"t6", 7},
        {"t7", 8},  {"s0", 9},  {"s1", 10}, {"s2", 11}, {"s3", 12}, {"s4", 13},  {"s5", 14}, {"fp", 15},
        {"s6", 15}, {"a0", 16}, {"a1", 17}, {"a2", 18}, {"a3", 19}, {"a4", 20},  {"a5", 21}, {"t8", 22},
        {"t9", 23}, {"t10", 24}, {"t11", 25}, {"ra", 26}, {"t12", 27}, {"pv", 27}, {"at", 28}, {"gp", 29},
        {"sp", 30}, {"zero", 31},
    };
    auto it = names.find(lower);
    if (it != names.end()) return it->second;
    if (lower.size() >= 2 && lower.size() <= 3 && lower[0] == '$' &&
        std::all_of(lower.begin() + 1, lower.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
        int n = std::stoi(lower.substr(1));
        if (n <= 31 && !(lower.size() == 3 && lower[1] == '0')) return n;
    }
    return -1;
}

// `fN` or `$fN`, N in 0..31.
int fpRegNumber(const std::string &lower) {
    std::string s = lower;
    if (!s.empty() && s[0] == '$') s = s.substr(1);
    if (s.size() < 2 || s.size() > 3 || s[0] != 'f') return -1;
    if (!std::all_of(s.begin() + 1, s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
        return -1;
    }
    if (s.size() == 3 && s[1] == '0') return -1;
    int n = std::stoi(s.substr(1));
    return n <= 31 ? n : -1;
}

int bareIntReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Symbol) return -1;
    return intRegNumber(toLower(s.text));
}

int bareFpReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Symbol) return -1;
    return fpRegNumber(toLower(s.text));
}

// An unsigned `(rb)` group holding exactly one integer register.
int baseReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Group || s.group.size() != 1) return -1;
    return bareIntReg(s.group[0]);
}

bool isNumeric(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Symbol) return false;
        if (s.kind == SylKind::Group && !isNumeric(s.group)) return false;
    }
    return true;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed operands aren't Alpha syntax; memory operands are written 'disp(rb)'");
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;
    if (syls.size() == 1) {
        if (int r = bareIntReg(syls[0]); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
        if (int r = bareFpReg(syls[0]); r >= 0) {
            op.kind = Operand::FReg;
            op.reg = r;
            return op;
        }
    }
    if (int r = baseReg(syls.back()); r >= 0) {
        op.kind = Operand::Based;
        op.reg = r;
        op.expr.assign(syls.begin(), syls.end() - 1);
        return op;
    }
    op.kind = isNumeric(syls) ? Operand::Imm : Operand::Mem;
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
            ctxLine.text = lineCtx->getText();
            if (!ctxLine.text.empty() && ctxLine.text.back() == '\n') ctxLine.text.pop_back();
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

// --- Instruction tables (Alpha Architecture Reference Manual, Appendix C) ------------------

// Operand shape of an instruction, beyond its opcode/function.
enum class Shape {
    MemInt,      // ra,disp(rb)
    MemFp,       // fa,disp(rb)
    MiscNone,    // (opcode 0x18) no operands
    MiscRa,      // ra
    MiscRb,      // (rb) or 0(rb)
    BranchInt,   // ra,label
    BranchFp,    // fa,label
    BranchUncond,// [ra,]label
    Jump,        // [ra,](rb)[,hint] or none
    Op3,         // ra,rb|lit,rc
    Op3RegOnly,  // ra,rb,rc
    Op2,         // rb|lit,rc (ra = r31)
    Op2RegOnly,  // rb,rc (ra = r31)
    Op1,         // rc (implver)
    Fp3,         // fa,fb,fc
    Fp2,         // fb,fc (fa = f31)
    FpFpcr,      // fa, or fa,fa,fa
    IntToFp,     // ra,fc (fb = f31)
    FpToInt,     // fa,rc (rb = r31)
    Pal,         // call_pal func
    PalNamed,    // fixed CALL_PAL function, no operands
};

struct InstrSpec {
    uint8_t opcode;
    uint32_t function;  // operate function, FP function, misc/jump field, PAL function
    Shape shape;
};

using InstrTable = std::unordered_map<std::string, InstrSpec>;

void addFpQualified(InstrTable &t, uint8_t opcode, const std::string &base, uint32_t low, Shape shape,
                    const std::vector<std::pair<std::string, uint32_t>> &traps,
                    const std::vector<std::pair<std::string, uint32_t>> &rounds) {
    for (const auto &[tq, tb] : traps) {
        for (const auto &[rq, rb] : rounds) {
            std::string q = tq + rq;
            t[q.empty() ? base : base + "/" + q] = {opcode, (tb << 8) | (rb << 6) | low, shape};
        }
    }
}

const InstrTable &instrTable() {
    static const InstrTable table = [] {
        InstrTable t;
        for (const auto &[mn, op] : std::vector<std::pair<std::string, uint8_t>>{
                 {"lda", 0x08}, {"ldah", 0x09}, {"ldbu", 0x0A}, {"ldq_u", 0x0B}, {"ldwu", 0x0C},
                 {"stw", 0x0D}, {"stb", 0x0E}, {"stq_u", 0x0F}, {"ldl", 0x28}, {"ldq", 0x29},
                 {"ldl_l", 0x2A}, {"ldq_l", 0x2B}, {"stl", 0x2C}, {"stq", 0x2D}, {"stl_c", 0x2E},
                 {"stq_c", 0x2F}}) {
            t[mn] = {op, 0, Shape::MemInt};
        }
        for (const auto &[mn, op] : std::vector<std::pair<std::string, uint8_t>>{
                 {"ldf", 0x20}, {"ldg", 0x21}, {"lds", 0x22}, {"ldt", 0x23},
                 {"stf", 0x24}, {"stg", 0x25}, {"sts", 0x26}, {"stt", 0x27}}) {
            t[mn] = {op, 0, Shape::MemFp};
        }
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"trapb", 0x0000}, {"excb", 0x0400}, {"mb", 0x4000}, {"wmb", 0x4400}}) {
            t[mn] = {0x18, fn, Shape::MiscNone};
        }
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"fetch", 0x8000}, {"fetch_m", 0xA000}, {"ecb", 0xE800}, {"wh64", 0xF800}, {"wh64en", 0xFC00}}) {
            t[mn] = {0x18, fn, Shape::MiscRb};
        }
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"rpcc", 0xC000}, {"rc", 0xE000}, {"rs", 0xF000}}) {
            t[mn] = {0x18, fn, Shape::MiscRa};
        }
        for (const auto &[mn, op] : std::vector<std::pair<std::string, uint8_t>>{
                 {"blbc", 0x38}, {"beq", 0x39}, {"blt", 0x3A}, {"ble", 0x3B},
                 {"blbs", 0x3C}, {"bne", 0x3D}, {"bge", 0x3E}, {"bgt", 0x3F}}) {
            t[mn] = {op, 0, Shape::BranchInt};
        }
        for (const auto &[mn, op] : std::vector<std::pair<std::string, uint8_t>>{
                 {"fbeq", 0x31}, {"fblt", 0x32}, {"fble", 0x33}, {"fbne", 0x35}, {"fbge", 0x36}, {"fbgt", 0x37}}) {
            t[mn] = {op, 0, Shape::BranchFp};
        }
        t["br"] = {0x30, 31, Shape::BranchUncond};
        t["bsr"] = {0x34, 26, Shape::BranchUncond};
        t["jmp"] = {0x1A, 0, Shape::Jump};
        t["jsr"] = {0x1A, 1, Shape::Jump};
        t["ret"] = {0x1A, 2, Shape::Jump};
        t["jsr_coroutine"] = {0x1A, 3, Shape::Jump};

        const std::vector<std::tuple<uint8_t, std::string, uint32_t>> op3 = {
            {0x10, "addl", 0x00},    {0x10, "s4addl", 0x02}, {0x10, "subl", 0x09},   {0x10, "s4subl", 0x0B},
            {0x10, "cmpbge", 0x0F},  {0x10, "s8addl", 0x12}, {0x10, "s8subl", 0x1B}, {0x10, "cmpult", 0x1D},
            {0x10, "addq", 0x20},    {0x10, "s4addq", 0x22}, {0x10, "subq", 0x29},   {0x10, "s4subq", 0x2B},
            {0x10, "cmpeq", 0x2D},   {0x10, "s8addq", 0x32}, {0x10, "s8subq", 0x3B}, {0x10, "cmpule", 0x3D},
            {0x10, "addl/v", 0x40},  {0x10, "subl/v", 0x49}, {0x10, "cmplt", 0x4D},  {0x10, "addq/v", 0x60},
            {0x10, "subq/v", 0x69},  {0x10, "cmple", 0x6D},
            {0x11, "and", 0x00},     {0x11, "bic", 0x08},     {0x11, "cmovlbs", 0x14}, {0x11, "cmovlbc", 0x16},
            {0x11, "bis", 0x20},     {0x11, "cmoveq", 0x24},  {0x11, "cmovne", 0x26},  {0x11, "ornot", 0x28},
            {0x11, "xor", 0x40},     {0x11, "cmovlt", 0x44},  {0x11, "cmovge", 0x46},  {0x11, "eqv", 0x48},
            {0x11, "cmovle", 0x64},  {0x11, "cmovgt", 0x66},
            {0x11, "or", 0x20},      {0x11, "andnot", 0x08},  {0x11, "xornot", 0x48},
            {0x12, "mskbl", 0x02},   {0x12, "extbl", 0x06},   {0x12, "insbl", 0x0B},   {0x12, "mskwl", 0x12},
            {0x12, "extwl", 0x16},   {0x12, "inswl", 0x1B},   {0x12, "mskll", 0x22},   {0x12, "extll", 0x26},
            {0x12, "insll", 0x2B},   {0x12, "zap", 0x30},     {0x12, "zapnot", 0x31},  {0x12, "mskql", 0x32},
            {0x12, "srl", 0x34},     {0x12, "extql", 0x36},   {0x12, "sll", 0x39},     {0x12, "insql", 0x3B},
            {0x12, "sra", 0x3C},     {0x12, "mskwh", 0x52},   {0x12, "inswh", 0x57},   {0x12, "extwh", 0x5A},
            {0x12, "msklh", 0x62},   {0x12, "inslh", 0x67},   {0x12, "extlh", 0x6A},   {0x12, "mskqh", 0x72},
            {0x12, "insqh", 0x77},   {0x12, "extqh", 0x7A},
            {0x13, "mull", 0x00},    {0x13, "mulq", 0x20},    {0x13, "umulh", 0x30},   {0x13, "mull/v", 0x40},
            {0x13, "mulq/v", 0x60},
            {0x1C, "minsb8", 0x38},  {0x1C, "minsw4", 0x39},  {0x1C, "minub8", 0x3A},  {0x1C, "minuw4", 0x3B},
            {0x1C, "maxub8", 0x3C},  {0x1C, "maxuw4", 0x3D},  {0x1C, "maxsb8", 0x3E},  {0x1C, "maxsw4", 0x3F},
        };
        for (const auto &[op, mn, fn] : op3) t[mn] = {op, fn, Shape::Op3};
        t["perr"] = {0x1C, 0x31, Shape::Op3RegOnly};
        t["amask"] = {0x11, 0x61, Shape::Op2};
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"sextb", 0x00}, {"sextw", 0x01}, {"ctpop", 0x30}, {"ctlz", 0x32}, {"cttz", 0x33},
                 {"unpkbw", 0x34}, {"unpkbl", 0x35}, {"pkwb", 0x36}, {"pklb", 0x37}}) {
            t[mn] = {0x1C, fn, Shape::Op2RegOnly};
        }
        t["implver"] = {0x11, 0x6C, Shape::Op1};
        t["itofs"] = {0x14, 0x004, Shape::IntToFp};
        t["itoff"] = {0x14, 0x014, Shape::IntToFp};
        t["itoft"] = {0x14, 0x024, Shape::IntToFp};
        t["ftoit"] = {0x1C, 0x70, Shape::FpToInt};
        t["ftois"] = {0x1C, 0x78, Shape::FpToInt};

        // FP function field: trap qualifier <10:8>, rounding <7:6>, source type and function <5:0>.
        const std::vector<std::pair<std::string, uint32_t>> rndIeee = {{"", 2}, {"c", 0}, {"m", 1}, {"d", 3}};
        const std::vector<std::pair<std::string, uint32_t>> rndVax = {{"", 2}, {"c", 0}};
        const std::vector<std::pair<std::string, uint32_t>> rndNone = {{"", 2}};
        const std::vector<std::pair<std::string, uint32_t>> trapIeee = {{"", 0}, {"u", 1}, {"su", 5}, {"sui", 7}};
        const std::vector<std::pair<std::string, uint32_t>> trapVax = {{"", 0}, {"u", 1}, {"s", 4}, {"su", 5}};
        for (const auto &[mn, low] : std::vector<std::pair<std::string, uint32_t>>{
                 {"adds", 0x00}, {"subs", 0x01}, {"muls", 0x02}, {"divs", 0x03},
                 {"addt", 0x20}, {"subt", 0x21}, {"mult", 0x22}, {"divt", 0x23}}) {
            addFpQualified(t, 0x16, mn, low, Shape::Fp3, trapIeee, rndIeee);
        }
        addFpQualified(t, 0x16, "cvtts", 0x2C, Shape::Fp2, trapIeee, rndIeee);
        addFpQualified(t, 0x16, "cvttq", 0x2F, Shape::Fp2, {{"", 0}, {"v", 1}, {"sv", 5}, {"svi", 7}}, rndIeee);
        addFpQualified(t, 0x16, "cvtqs", 0x3C, Shape::Fp2, {{"", 0}, {"sui", 7}}, rndIeee);
        addFpQualified(t, 0x16, "cvtqt", 0x3E, Shape::Fp2, {{"", 0}, {"sui", 7}}, rndIeee);
        for (const auto &[mn, low] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cmptun", 0x24}, {"cmpteq", 0x25}, {"cmptlt", 0x26}, {"cmptle", 0x27}}) {
            addFpQualified(t, 0x16, mn, low, Shape::Fp3, {{"", 0}, {"su", 5}}, rndNone);
        }
        t["cvtst"] = {0x16, 0x2AC, Shape::Fp2};
        t["cvtst/s"] = {0x16, 0x6AC, Shape::Fp2};
        for (const auto &[mn, low] : std::vector<std::pair<std::string, uint32_t>>{
                 {"addf", 0x00}, {"subf", 0x01}, {"mulf", 0x02}, {"divf", 0x03},
                 {"addg", 0x20}, {"subg", 0x21}, {"mulg", 0x22}, {"divg", 0x23}}) {
            addFpQualified(t, 0x15, mn, low, Shape::Fp3, trapVax, rndVax);
        }
        for (const auto &[mn, low] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cvtdg", 0x1E}, {"cvtgf", 0x2C}, {"cvtgd", 0x2D}}) {
            addFpQualified(t, 0x15, mn, low, Shape::Fp2, trapVax, rndVax);
        }
        addFpQualified(t, 0x15, "cvtgq", 0x2F, Shape::Fp2, {{"", 0}, {"v", 1}, {"s", 4}, {"sv", 5}}, rndVax);
        addFpQualified(t, 0x15, "cvtqf", 0x3C, Shape::Fp2, {{"", 0}}, rndVax);
        addFpQualified(t, 0x15, "cvtqg", 0x3E, Shape::Fp2, {{"", 0}}, rndVax);
        for (const auto &[mn, low] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cmpgeq", 0x25}, {"cmpglt", 0x26}, {"cmpgle", 0x27}}) {
            addFpQualified(t, 0x15, mn, low, Shape::Fp3, {{"", 0}, {"s", 4}}, rndNone);
        }
        addFpQualified(t, 0x14, "sqrtf", 0x0A, Shape::Fp2, trapVax, rndVax);
        addFpQualified(t, 0x14, "sqrtg", 0x2A, Shape::Fp2, trapVax, rndVax);
        addFpQualified(t, 0x14, "sqrts", 0x0B, Shape::Fp2, trapIeee, rndIeee);
        addFpQualified(t, 0x14, "sqrtt", 0x2B, Shape::Fp2, trapIeee, rndIeee);
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cpys", 0x020}, {"cpysn", 0x021}, {"cpyse", 0x022}, {"fcmoveq", 0x02A}, {"fcmovne", 0x02B},
                 {"fcmovlt", 0x02C}, {"fcmovge", 0x02D}, {"fcmovle", 0x02E}, {"fcmovgt", 0x02F}}) {
            t[mn] = {0x17, fn, Shape::Fp3};
        }
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cvtlq", 0x010}, {"cvtql", 0x030}, {"cvtql/v", 0x130}, {"cvtql/sv", 0x530}}) {
            t[mn] = {0x17, fn, Shape::Fp2};
        }
        t["mt_fpcr"] = {0x17, 0x024, Shape::FpFpcr};
        t["mf_fpcr"] = {0x17, 0x025, Shape::FpFpcr};

        t["call_pal"] = {0x00, 0, Shape::Pal};
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint32_t>>{
                 {"halt", 0x00}, {"draina", 0x02}, {"bpt", 0x80}, {"bugchk", 0x81}, {"imb", 0x86},
                 {"rduniq", 0x9E}, {"wruniq", 0x9F}, {"gentrap", 0xAA}}) {
            t[mn] = {0x00, fn, Shape::PalNamed};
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
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line, e.msg));
            }
        }
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
            case Line::AsmLine:
                return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emitAddress32(e);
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

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            unsigned long long v = 0;
            try {
                if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
                    v = std::stoull(t.substr(2), nullptr, 16);
                } else {
                    v = std::stoull(t);
                }
            } catch (const std::exception &) {
                fail("number '" + t + "' is out of range");
            }
            if (v > 0xFFFFFFFFull) fail("number '" + t + "' is out of 32-bit range");
            return static_cast<uint32_t>(v);
        }
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && wasLocalAddress) *wasLocalAddress = true;
            return it->second;
        }
        if (intRegNumber(toLower(syl.text)) >= 0 || fpRegNumber(toLower(syl.text)) >= 0) {
            fail("register '" + syl.text + "' can't be used in an expression");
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

    // --- word emission (Alpha is little-endian) -------------------------
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint16_t v) {
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }
    void emit32(uint32_t v) {
        emit16(static_cast<uint16_t>(v & 0xFFFF));
        emit16(static_cast<uint16_t>((v >> 16) & 0xFFFF));
    }

    void emitAddress32(const std::vector<Syllable> &expr) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(expr, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..", kAlphaRelocAbs32});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kAlphaRelocAbs32});
        }
        emit32(v);
    }

    // --- operand checks -----------------------------------------------------
    static void requireCount(const std::vector<Operand> &ops, size_t n, const std::string &mn, const char *form) {
        if (ops.size() != n) {
            fail("'" + mn + "' takes " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + " (" + form +
                 "), got " + std::to_string(ops.size()));
        }
    }
    static uint32_t intReg(const Operand &op, const std::string &mn, int pos) {
        if (op.kind != Operand::Reg) {
            fail("'" + mn + "' operand " + std::to_string(pos) + " must be an integer register");
        }
        return static_cast<uint32_t>(op.reg);
    }
    static uint32_t fpReg(const Operand &op, const std::string &mn, int pos) {
        if (op.kind != Operand::FReg) {
            fail("'" + mn + "' operand " + std::to_string(pos) + " must be a floating-point register");
        }
        return static_cast<uint32_t>(op.reg);
    }
    static uint32_t baseOnly(const Operand &op, const std::string &mn, int pos) {
        if (op.kind != Operand::Based || !op.expr.empty()) {
            fail("'" + mn + "' operand " + std::to_string(pos) + " must be '(reg)'");
        }
        return static_cast<uint32_t>(op.reg);
    }

    int32_t evalSigned(const std::vector<Syllable> &expr) { return static_cast<int32_t>(evalExpr(expr)); }

    // --- instruction formats ---------------------------------------------
    void emitMem(uint32_t opcode, uint32_t ra, uint32_t rb, uint32_t disp16) {
        emit32((opcode << 26) | (ra << 21) | (rb << 16) | (disp16 & 0xFFFFu));
    }
    void emitOperate(uint32_t opcode, uint32_t ra, const Operand &b, uint32_t function, uint32_t rc,
                     const std::string &mn, int pos, bool allowLiteral) {
        if (b.kind == Operand::Reg) {
            emit32((opcode << 26) | (ra << 21) | (static_cast<uint32_t>(b.reg) << 16) | (function << 5) | rc);
            return;
        }
        if (!allowLiteral) fail("'" + mn + "' operand " + std::to_string(pos) + " must be an integer register");
        if (b.kind != Operand::Imm) {
            fail("'" + mn + "' operand " + std::to_string(pos) + " must be an integer register or a 0..255 literal");
        }
        int32_t v = evalSigned(b.expr);
        if (v < 0 || v > 255) fail("'" + mn + "' literal " + std::to_string(v) + " is out of 0..255 range");
        emit32((opcode << 26) | (ra << 21) | (static_cast<uint32_t>(v) << 13) | (1u << 12) | (function << 5) | rc);
    }
    void emitFp(uint32_t opcode, uint32_t fa, uint32_t fb, uint32_t function, uint32_t fc) {
        emit32((opcode << 26) | (fa << 21) | (fb << 16) | (function << 5) | fc);
    }

    // `disp(rb)`, `(rb)`, or a bare displacement (base r31). A symbolic displacement takes the
    // high half of the address for `ldah` and the low half otherwise (see AlphaAssembler.h).
    void encodeMemory(uint32_t opcode, uint32_t ra, const Operand &op, const std::string &mn) {
        uint32_t rb = 31;
        std::vector<Syllable> dispExpr;
        if (op.kind == Operand::Based) {
            rb = static_cast<uint32_t>(op.reg);
            dispExpr = op.expr;
        } else if (op.kind == Operand::Imm || op.kind == Operand::Mem) {
            dispExpr = op.expr;
        } else {
            fail("'" + mn + "' operand 2 must be a memory operand 'disp(reg)'");
        }
        if (dispExpr.empty()) {
            emitMem(opcode, ra, rb, 0);
            return;
        }
        if (isNumeric(dispExpr)) {
            int32_t v = evalSigned(dispExpr);
            if (v < -32768 || v > 32767) {
                fail("'" + mn + "' displacement " + std::to_string(v) + " is out of -32768..32767 range");
            }
            emitMem(opcode, ra, rb, static_cast<uint32_t>(v));
            return;
        }
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t full = evalExpr(dispExpr, &externalName, &needsBaseShift);
        bool high = opcode == 0x09;
        uint32_t disp16 = high ? (((full >> 16) + ((full & 0x8000u) ? 1u : 0u)) & 0xFFFFu) : (full & 0xFFFFu);
        if (stage_ == 2 && allowExternal_) {
            uint16_t kind = high ? kAlphaRelocHigh : kAlphaRelocLow;
            if (needsBaseShift) relocations_.push_back({offset_, "..", kind});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kind});
        }
        emitMem(opcode, ra, rb, disp16);
    }

    void encodeBranch(uint32_t opcode, uint32_t ra, const Operand &target, const std::string &mn) {
        if (target.kind != Operand::Mem) fail("'" + mn + "' branch target must be a label");
        std::string externalName;
        uint32_t targetAddr = evalExpr(target.expr, &externalName);
        if (stage_ == 2 && !externalName.empty()) {
            fail("'" + mn + "' branch target '" + externalName + "' isn't defined in this file");
        }
        int64_t delta = static_cast<int64_t>(targetAddr) - static_cast<int64_t>(orgBase_ + offset_ + 4);
        if (stage_ == 2 && delta % 4 != 0) fail("'" + mn + "' branch target isn't 4-byte aligned");
        int64_t rel = delta / 4;
        if (stage_ == 2 && (rel < -(1 << 20) || rel > (1 << 20) - 1)) {
            fail("'" + mn + "' branch target out of 21-bit range");
        }
        emit32((opcode << 26) | (ra << 21) | (static_cast<uint32_t>(rel) & 0x1FFFFFu));
    }

    // jmp/jsr/ret/jsr_coroutine: `ra,(rb)[,hint]`, `(rb)`, or (ret/jsr_coroutine) no operands.
    void encodeJump(uint32_t kind, const std::vector<Operand> &ops, const std::string &mn) {
        uint32_t defaultRa = (kind == 1 || kind == 3) ? 26 : 31;
        uint32_t ra = defaultRa, rb = 26, hint = 0;
        if (ops.empty()) {
            if (kind != 2 && kind != 3) fail("'" + mn + "' needs a '(reg)' target operand");
            hint = 1;
        } else if (ops.size() == 1) {
            rb = baseOnly(ops[0], mn, 1);
        } else if (ops.size() == 2 || ops.size() == 3) {
            ra = intReg(ops[0], mn, 1);
            rb = baseOnly(ops[1], mn, 2);
            if (ops.size() == 3) {
                if (ops[2].kind != Operand::Imm) fail("'" + mn + "' hint operand must be a number");
                int32_t h = evalSigned(ops[2].expr);
                if (h < 0 || h > 0x3FFF) fail("'" + mn + "' hint " + std::to_string(h) + " is out of 0..16383 range");
                hint = static_cast<uint32_t>(h);
            }
        } else {
            fail("'" + mn + "' takes at most 3 operands (ra,(rb),hint), got " + std::to_string(ops.size()));
        }
        emitMem(0x1A, ra, rb, (kind << 14) | hint);
    }

    bool encodePseudo(const std::string &mn, const std::vector<Operand> &ops) {
        if (mn == "nop") {
            requireCount(ops, 0, mn, "none");
            emit32(0x47FF041Fu);  // bis zero,zero,zero
            return true;
        }
        if (mn == "unop") {
            requireCount(ops, 0, mn, "none");
            emit32(0x2FFE0000u);  // ldq_u zero,0(sp)
            return true;
        }
        if (mn == "fnop") {
            requireCount(ops, 0, mn, "none");
            emit32(0x5FFF041Fu);  // cpys f31,f31,f31
            return true;
        }
        if (mn == "clr") {
            requireCount(ops, 1, mn, "rc");
            emitMem(0x11, 31, 31, (0x20u << 5) | intReg(ops[0], mn, 1));
            return true;
        }
        // Two-operand integer forms: `op rb|lit,rc` with Ra = r31.
        static const std::unordered_map<std::string, std::pair<uint32_t, uint32_t>> twoOp = {
            {"mov", {0x11, 0x20}}, {"not", {0x11, 0x28}}, {"negl", {0x10, 0x09}},
            {"negq", {0x10, 0x29}}, {"sextl", {0x10, 0x00}},
        };
        if (auto it = twoOp.find(mn); it != twoOp.end()) {
            requireCount(ops, 2, mn, "rb,rc");
            emitOperate(it->second.first, 31, ops[0], it->second.second, intReg(ops[1], mn, 2), mn, 1, true);
            return true;
        }
        if (mn == "fmov" || mn == "fneg") {
            requireCount(ops, 2, mn, "fa,fc");
            uint32_t fa = fpReg(ops[0], mn, 1);
            emitFp(0x17, fa, fa, mn == "fmov" ? 0x020 : 0x021, fpReg(ops[1], mn, 2));
            return true;
        }
        if (mn == "fabs") {
            requireCount(ops, 2, mn, "fa,fc");
            emitFp(0x17, 31, fpReg(ops[0], mn, 1), 0x020, fpReg(ops[1], mn, 2));
            return true;
        }
        if (mn == "fclr") {
            requireCount(ops, 1, mn, "fc");
            emitFp(0x17, 31, 31, 0x020, fpReg(ops[0], mn, 1));
            return true;
        }
        return false;
    }

    void encodeInstr(const std::string &mn, const std::vector<Operand> &ops) {
        if (encodePseudo(mn, ops)) return;
        const InstrTable &table = instrTable();
        auto it = table.find(mn);
        if (it == table.end()) {
            std::string base = mn.substr(0, mn.find('/'));
            if (base != mn && table.count(base)) {
                fail("'" + mn + "': qualifier '" + mn.substr(base.size() + 1) + "' isn't valid for '" + base + "'");
            }
            fail("unknown instruction '" + mn + "'");
        }
        const InstrSpec &s = it->second;
        switch (s.shape) {
            case Shape::MemInt:
                requireCount(ops, 2, mn, "ra,disp(rb)");
                encodeMemory(s.opcode, intReg(ops[0], mn, 1), ops[1], mn);
                return;
            case Shape::MemFp:
                requireCount(ops, 2, mn, "fa,disp(rb)");
                encodeMemory(s.opcode, fpReg(ops[0], mn, 1), ops[1], mn);
                return;
            case Shape::MiscNone:
                requireCount(ops, 0, mn, "none");
                emitMem(s.opcode, 31, 31, s.function);
                return;
            case Shape::MiscRa:
                requireCount(ops, 1, mn, "ra");
                emitMem(s.opcode, intReg(ops[0], mn, 1), 31, s.function);
                return;
            case Shape::MiscRb: {
                requireCount(ops, 1, mn, "(rb)");
                const Operand &op = ops[0];
                if (op.kind != Operand::Based) fail("'" + mn + "' operand 1 must be '(reg)'");
                if (!op.expr.empty() && evalSigned(op.expr) != 0) {
                    fail("'" + mn + "' takes no displacement (its displacement field holds the function code)");
                }
                emitMem(s.opcode, 31, static_cast<uint32_t>(op.reg), s.function);
                return;
            }
            case Shape::BranchInt:
                requireCount(ops, 2, mn, "ra,label");
                encodeBranch(s.opcode, intReg(ops[0], mn, 1), ops[1], mn);
                return;
            case Shape::BranchFp:
                requireCount(ops, 2, mn, "fa,label");
                encodeBranch(s.opcode, fpReg(ops[0], mn, 1), ops[1], mn);
                return;
            case Shape::BranchUncond:
                if (ops.size() == 1) {
                    encodeBranch(s.opcode, s.function, ops[0], mn);
                    return;
                }
                requireCount(ops, 2, mn, "[ra,]label");
                encodeBranch(s.opcode, intReg(ops[0], mn, 1), ops[1], mn);
                return;
            case Shape::Jump:
                encodeJump(s.function, ops, mn);
                return;
            case Shape::Op3:
            case Shape::Op3RegOnly:
                requireCount(ops, 3, mn, "ra,rb,rc");
                emitOperate(s.opcode, intReg(ops[0], mn, 1), ops[1], s.function, intReg(ops[2], mn, 3), mn, 2,
                            s.shape == Shape::Op3);
                return;
            case Shape::Op2:
            case Shape::Op2RegOnly:
                requireCount(ops, 2, mn, "rb,rc");
                emitOperate(s.opcode, 31, ops[0], s.function, intReg(ops[1], mn, 2), mn, 1, s.shape == Shape::Op2);
                return;
            case Shape::Op1: {
                requireCount(ops, 1, mn, "rc");
                Operand one;
                one.kind = Operand::Imm;
                one.expr = {{0, SylKind::Number, "1", {}}};
                emitOperate(s.opcode, 31, one, s.function, intReg(ops[0], mn, 1), mn, 1, true);
                return;
            }
            case Shape::Fp3:
                requireCount(ops, 3, mn, "fa,fb,fc");
                emitFp(s.opcode, fpReg(ops[0], mn, 1), fpReg(ops[1], mn, 2), s.function, fpReg(ops[2], mn, 3));
                return;
            case Shape::Fp2:
                requireCount(ops, 2, mn, "fb,fc");
                emitFp(s.opcode, 31, fpReg(ops[0], mn, 1), s.function, fpReg(ops[1], mn, 2));
                return;
            case Shape::FpFpcr: {
                if (ops.size() == 1) {
                    uint32_t fa = fpReg(ops[0], mn, 1);
                    emitFp(s.opcode, fa, fa, s.function, fa);
                    return;
                }
                requireCount(ops, 3, mn, "fa or fa,fa,fa");
                uint32_t fa = fpReg(ops[0], mn, 1);
                if (fpReg(ops[1], mn, 2) != fa || fpReg(ops[2], mn, 3) != fa) {
                    fail("'" + mn + "' needs all three operands to name the same register");
                }
                emitFp(s.opcode, fa, fa, s.function, fa);
                return;
            }
            case Shape::IntToFp:
                requireCount(ops, 2, mn, "ra,fc");
                emitFp(s.opcode, intReg(ops[0], mn, 1), 31, s.function, fpReg(ops[1], mn, 2));
                return;
            case Shape::FpToInt:
                requireCount(ops, 2, mn, "fa,rc");
                emitFp(s.opcode, fpReg(ops[0], mn, 1), 31, s.function, intReg(ops[1], mn, 2));
                return;
            case Shape::Pal: {
                requireCount(ops, 1, mn, "function");
                if (ops[0].kind != Operand::Imm) fail("'call_pal' operand must be a number");
                uint32_t fn = evalExpr(ops[0].expr);
                if (!(fn <= 0x3F || (fn >= 0x80 && fn <= 0xBF))) {
                    std::ostringstream hex;
                    hex << std::hex << fn;
                    fail("'call_pal' function 0x" + hex.str() +
                         " is reserved (defined: 0x00-0x3F privileged, 0x80-0xBF unprivileged)");
                }
                emit32(fn);
                return;
            }
            case Shape::PalNamed:
                requireCount(ops, 0, mn, "none");
                emit32(s.function);
                return;
        }
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kAlphaCoffMachine;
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

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the codegen
// collects.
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

std::string assembleAlpha(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleAlphaDebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleAlphaObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
