#include "MipsAssembler.h"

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
    explicit AsmError(const std::string &m) : std::runtime_error("MipsAssembler: " + m), msg(m) {}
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

// Reg: a bare general-purpose register. Based: `disp(base)` or `(base)` (expr empty for the
// latter). Imm: a purely numeric expression. Mem: an expression naming a symbol.
struct Operand {
    enum Kind { Reg, Based, Imm, Mem } kind = Imm;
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

// o32 software names (with or without a leading '$'), or `$0`..`$31`.
int regNumber(const std::string &lower) {
    static const std::unordered_map<std::string, int> names = {
        {"zero", 0}, {"at", 1},  {"v0", 2},  {"v1", 3},  {"a0", 4},  {"a1", 5},  {"a2", 6},  {"a3", 7},
        {"t0", 8},   {"t1", 9},  {"t2", 10}, {"t3", 11}, {"t4", 12}, {"t5", 13}, {"t6", 14}, {"t7", 15},
        {"s0", 16},  {"s1", 17}, {"s2", 18}, {"s3", 19}, {"s4", 20}, {"s5", 21}, {"s6", 22}, {"s7", 23},
        {"t8", 24},  {"t9", 25}, {"k0", 26}, {"k1", 27}, {"gp", 28}, {"sp", 29}, {"fp", 30}, {"s8", 30},
        {"ra", 31},
    };
    std::string s = lower;
    bool dollar = !s.empty() && s[0] == '$';
    if (dollar) s = s.substr(1);
    auto it = names.find(s);
    if (it != names.end()) return it->second;
    if (dollar && !s.empty() && s.size() <= 2 &&
        std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
        if (s.size() == 2 && s[0] == '0') return -1;
        int n = std::stoi(s);
        if (n <= 31) return n;
    }
    return -1;
}

int bareReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Symbol) return -1;
    return regNumber(toLower(s.text));
}

// An unsigned `(base)` group holding exactly one register.
int baseReg(const Syllable &s) {
    if (s.sign != 0 || s.kind != SylKind::Group || s.group.size() != 1) return -1;
    return bareReg(s.group[0]);
}

bool isNumeric(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Symbol) return false;
        if (s.kind == SylKind::Group && !isNumeric(s.group)) return false;
    }
    return true;
}

// A `$`-prefixed or o32-named symbol that isn't one of the 32 registers (`$32`, `$f0`, `r5`).
bool looksLikeRegister(const std::vector<Syllable> &syls) {
    if (syls.size() != 1 || syls[0].kind != SylKind::Symbol || syls[0].sign != 0) return false;
    return !syls[0].text.empty() && syls[0].text[0] == '$';
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed operands aren't MIPS syntax; memory operands are written 'disp(base)'");
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;
    if (syls.size() == 1) {
        if (int r = bareReg(syls[0]); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            return op;
        }
    }
    if (looksLikeRegister(syls)) fail("unknown register '" + syls[0].text + "'");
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

// Real MIPS mnemonics this target deliberately doesn't implement, with the reason.
const std::unordered_map<std::string, std::string> &outOfScope() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        for (const char *m : {"mul", "madd", "maddu", "msub", "msubu", "clz", "clo", "ssnop", "ehb", "wait",
                              "sdbbp", "deret", "di", "ei", "rdhwr", "rdpgpr", "wrpgpr", "seb", "seh", "wsbh",
                              "ext", "ins", "rotr", "rotrv", "jalr.hb", "jr.hb", "synci", "pause"}) {
            t[m] = "a MIPS32 instruction";
        }
        for (const char *m : {"movn", "movz", "movf", "movt", "pref", "prefx"}) t[m] = "a MIPS IV instruction";
        for (const char *m : {"dadd", "daddu", "daddi", "daddiu", "dsub", "dsubu", "dmult", "dmultu", "ddiv",
                              "ddivu", "dsll", "dsrl", "dsra", "dsll32", "dsrl32", "dsra32", "dsllv", "dsrlv",
                              "dsrav", "ld", "sd", "ldl", "ldr", "sdl", "sdr", "lwu", "lld", "scd", "dmfc0",
                              "dmtc0"}) {
            t[m] = "a 64-bit MIPS III instruction";
        }
        for (const char *m : {"lwc1", "swc1", "ldc1", "sdc1", "mfc1", "mtc1", "cfc1", "ctc1", "bc1t", "bc1f",
                              "bc1tl", "bc1fl", "add.s", "add.d", "sub.s", "sub.d", "mul.s", "mul.d", "div.s",
                              "div.d", "mov.s", "mov.d", "abs.s", "abs.d", "neg.s", "neg.d", "sqrt.s", "sqrt.d",
                              "cvt.s.d", "cvt.d.s", "cvt.s.w", "cvt.d.w", "cvt.w.s", "cvt.w.d", "c.eq.s",
                              "c.eq.d", "c.lt.s", "c.lt.d", "c.le.s", "c.le.d", "trunc.w.s", "trunc.w.d",
                              "round.w.s", "round.w.d", "ceil.w.s", "ceil.w.d", "floor.w.s", "floor.w.d"}) {
            t[m] = "a floating-point (CP1) instruction";
        }
        for (const char *m : {"lwc2", "swc2", "mfc2", "mtc2", "cfc2", "ctc2", "bc2t", "bc2f", "cop2", "lwc3",
                              "swc3", "cop3"}) {
            t[m] = "a CP2/CP3 coprocessor instruction";
        }
        t["rfe"] = "an R2000/R3000-only CP0 instruction (the R4000 uses 'eret')";
        return t;
    }();
    return table;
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
        if (instr->operand().empty()) fail("'" + mnemonic + "' needs at least one value");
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
        fail("'" + mnemonic + "' is " + oos->second + "; this target implements MIPS II with R4000 CP0");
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

// --- Instruction tables (MIPS IV Instruction Set rev 3.2, chapter 3; R4000 User's Manual
// chapter 5 for the CP0 instructions) ---------------------------------------------------

enum class Shape {
    R3,          // rd,rs,rt
    ShiftV,      // rd,rt,rs
    ShiftI,      // rd,rt,sa
    MulDiv,      // rs,rt
    MoveFrom,    // rd (mfhi/mflo)
    MoveTo,      // rs (mthi/mtlo)
    Jr,          // rs
    Jalr,        // [rd,]rs
    Syscall,     // [code]
    Break,       // [code[,code2]]
    NoOperand,   // fixed word
    Trap,        // rs,rt[,code]
    TrapImm,     // rs,simm (REGIMM)
    ImmSigned,   // rt,rs,simm
    ImmUnsigned, // rt,rs,uimm (andi/xori; ori also takes a label's low half)
    Lui,         // rt,uimm or rt,label (high half)
    Mem,         // rt,disp(base)
    Cache,       // op,disp(base)
    Branch2,     // rs,rt,label
    Branch1,     // rs,label (opcode with rt=0)
    BranchRegimm,// rs,label (REGIMM rt code)
    Jump,        // target
    Cop0Move,    // rt,rd
};

struct InstrSpec {
    uint8_t opcode;
    uint8_t function;  // SPECIAL funct, REGIMM rt code, or COP0 rs/funct field
    Shape shape;
};

using InstrTable = std::unordered_map<std::string, InstrSpec>;

const InstrTable &instrTable() {
    static const InstrTable table = [] {
        InstrTable t;
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint8_t>>{
                 {"add", 0x20}, {"addu", 0x21}, {"sub", 0x22}, {"subu", 0x23}, {"and", 0x24}, {"or", 0x25},
                 {"xor", 0x26}, {"nor", 0x27}, {"slt", 0x2A}, {"sltu", 0x2B}}) {
            t[mn] = {0x00, fn, Shape::R3};
        }
        t["sllv"] = {0x00, 0x04, Shape::ShiftV};
        t["srlv"] = {0x00, 0x06, Shape::ShiftV};
        t["srav"] = {0x00, 0x07, Shape::ShiftV};
        t["sll"] = {0x00, 0x00, Shape::ShiftI};
        t["srl"] = {0x00, 0x02, Shape::ShiftI};
        t["sra"] = {0x00, 0x03, Shape::ShiftI};
        t["mult"] = {0x00, 0x18, Shape::MulDiv};
        t["multu"] = {0x00, 0x19, Shape::MulDiv};
        t["div"] = {0x00, 0x1A, Shape::MulDiv};
        t["divu"] = {0x00, 0x1B, Shape::MulDiv};
        t["mfhi"] = {0x00, 0x10, Shape::MoveFrom};
        t["mflo"] = {0x00, 0x12, Shape::MoveFrom};
        t["mthi"] = {0x00, 0x11, Shape::MoveTo};
        t["mtlo"] = {0x00, 0x13, Shape::MoveTo};
        t["jr"] = {0x00, 0x08, Shape::Jr};
        t["jalr"] = {0x00, 0x09, Shape::Jalr};
        t["syscall"] = {0x00, 0x0C, Shape::Syscall};
        t["break"] = {0x00, 0x0D, Shape::Break};
        t["sync"] = {0x00, 0x0F, Shape::NoOperand};
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint8_t>>{
                 {"tge", 0x30}, {"tgeu", 0x31}, {"tlt", 0x32}, {"tltu", 0x33}, {"teq", 0x34}, {"tne", 0x36}}) {
            t[mn] = {0x00, fn, Shape::Trap};
        }
        for (const auto &[mn, rt] : std::vector<std::pair<std::string, uint8_t>>{
                 {"tgei", 0x08}, {"tgeiu", 0x09}, {"tlti", 0x0A}, {"tltiu", 0x0B}, {"teqi", 0x0C}, {"tnei", 0x0E}}) {
            t[mn] = {0x01, rt, Shape::TrapImm};
        }
        for (const auto &[mn, rt] : std::vector<std::pair<std::string, uint8_t>>{
                 {"bltz", 0x00}, {"bgez", 0x01}, {"bltzl", 0x02}, {"bgezl", 0x03},
                 {"bltzal", 0x10}, {"bgezal", 0x11}, {"bltzall", 0x12}, {"bgezall", 0x13}}) {
            t[mn] = {0x01, rt, Shape::BranchRegimm};
        }
        t["j"] = {0x02, 0, Shape::Jump};
        t["jal"] = {0x03, 0, Shape::Jump};
        t["beq"] = {0x04, 0, Shape::Branch2};
        t["bne"] = {0x05, 0, Shape::Branch2};
        t["blez"] = {0x06, 0, Shape::Branch1};
        t["bgtz"] = {0x07, 0, Shape::Branch1};
        t["beql"] = {0x14, 0, Shape::Branch2};
        t["bnel"] = {0x15, 0, Shape::Branch2};
        t["blezl"] = {0x16, 0, Shape::Branch1};
        t["bgtzl"] = {0x17, 0, Shape::Branch1};
        t["addi"] = {0x08, 0, Shape::ImmSigned};
        t["addiu"] = {0x09, 0, Shape::ImmSigned};
        t["slti"] = {0x0A, 0, Shape::ImmSigned};
        t["sltiu"] = {0x0B, 0, Shape::ImmSigned};
        t["andi"] = {0x0C, 0, Shape::ImmUnsigned};
        t["ori"] = {0x0D, 0, Shape::ImmUnsigned};
        t["xori"] = {0x0E, 0, Shape::ImmUnsigned};
        t["lui"] = {0x0F, 0, Shape::Lui};
        for (const auto &[mn, op] : std::vector<std::pair<std::string, uint8_t>>{
                 {"lb", 0x20}, {"lh", 0x21}, {"lwl", 0x22}, {"lw", 0x23}, {"lbu", 0x24}, {"lhu", 0x25},
                 {"lwr", 0x26}, {"sb", 0x28}, {"sh", 0x29}, {"swl", 0x2A}, {"sw", 0x2B}, {"swr", 0x2E},
                 {"ll", 0x30}, {"sc", 0x38}}) {
            t[mn] = {op, 0, Shape::Mem};
        }
        t["cache"] = {0x2F, 0, Shape::Cache};
        t["mfc0"] = {0x10, 0x00, Shape::Cop0Move};
        t["mtc0"] = {0x10, 0x04, Shape::Cop0Move};
        for (const auto &[mn, fn] : std::vector<std::pair<std::string, uint8_t>>{
                 {"tlbr", 0x01}, {"tlbwi", 0x02}, {"tlbwr", 0x06}, {"tlbp", 0x08}, {"eret", 0x18}}) {
            t[mn] = {0x10, fn, Shape::NoOperand};
        }
        return t;
    }();
    return table;
}

bool isBranchOrJump(const std::string &mnemonic) {
    static const std::unordered_set<std::string> set = {
        "beq",  "bne",    "blez",   "bgtz",    "beql",    "bnel", "blezl", "bgtzl", "bltz", "bgez",
        "bltzl", "bgezl", "bltzal", "bgezal", "bltzall", "bgezall", "j",   "jal",   "jr",   "jalr",
        "b",    "bal",    "beqz",   "bnez",    "eret"};
    return set.count(mnemonic) > 0;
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
        prevBranch_.clear();
        definedThisPass_.clear();
        for (size_t i = 0; i < lines.size(); i++) {
            try {
                processLine(lines[i], i + 1 < lines.size() ? &lines[i + 1] : nullptr);
            } catch (const AsmError &e) {
                fail(withSourceLine(lines[i], e.msg));
            }
        }
    }

    void processLine(const Line &line, const Line *next) {
        for (const auto &lbl : line.labels) defineLabel(lbl);
        switch (line.kind) {
            case Line::None:
            case Line::AsmLine:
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
                prevBranch_.clear();
                return;
            case Line::Dw:
                prevBranch_.clear();
                for (const auto &e : line.exprList) {
                    std::string externalName;
                    bool needsBaseShift = false;
                    uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
                    if (stage_ == 2 && allowExternal_) {
                        if (needsBaseShift) relocations_.push_back({offset_, "..", kMipsRelocAbs32});
                        if (!externalName.empty()) relocations_.push_back({offset_, externalName, kMipsRelocAbs32});
                    }
                    emit32(v);
                }
                return;
            case Line::Db:
                prevBranch_.clear();
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(dataConstant(e, -128, 255, "db")));
                return;
            case Line::Dh:
                prevBranch_.clear();
                for (const auto &e : line.exprList) emit16(static_cast<uint16_t>(dataConstant(e, -32768, 65535, "dh")));
                return;
            case Line::Instr: {
                if (!prevBranch_.empty() && isBranchOrJump(line.mnemonic)) {
                    fail("'" + line.mnemonic + "' in the delay slot of '" + prevBranch_ +
                         "' is unpredictable; put another instruction (e.g. 'nop') in the slot");
                }
                if (((orgBase_ + offset_) & 3u) != 0) fail("instruction at a misaligned address (after a 'db'/'dh')");
                encodeInstr(line.mnemonic, line.operands, next);
                // eret has no delay slot; every other transfer has exactly one.
                prevBranch_ = isBranchOrJump(line.mnemonic) && line.mnemonic != "eret" ? line.mnemonic : "";
                return;
            }
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    void defineLabel(const std::string &lbl) {
        if (regNumber(toLower(lbl)) >= 0) fail("'" + lbl + "' is a register name and can't be a label");
        if (!definedThisPass_.insert(lbl).second) fail("label '" + lbl + "' is defined twice");
        labels_[lbl] = orgBase_ + offset_;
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
        return total;
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress, std::string *externalName,
                             bool *needsBaseShift) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group, externalName, needsBaseShift);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            try {
                unsigned long v = (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X'))
                                      ? std::stoul(t.substr(2), nullptr, 16)
                                      : std::stoul(t);
                if (v > 0xFFFFFFFFul) throw std::out_of_range(t);
                return static_cast<uint32_t>(v);
            } catch (const std::logic_error &) {
                fail("number '" + t + "' doesn't fit in 32 bits");
            }
        }
        if (regNumber(toLower(syl.text)) >= 0) fail("register '" + syl.text + "' can't be used as a value here");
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

    // True when every symbol in the expression is an `=` equate (so its value is a constant).
    bool isConstant(const std::vector<Syllable> &syls) const {
        for (const auto &s : syls) {
            if (s.kind == SylKind::Symbol && !equates_.count(s.text)) {
                // Not yet seen on pass 1 (a forward equate): decided on pass 2.
                if (stage_ == 1 && !labels_.count(s.text)) continue;
                return false;
            }
            if (s.kind == SylKind::Group && !isConstant(s.group)) return false;
        }
        return true;
    }

    int64_t constantValue(const Operand &op, const std::string &what) {
        if (op.kind == Operand::Reg) fail(what + " must be a constant, not a register");
        if (op.kind == Operand::Based) fail(what + " must be a constant, not a memory operand");
        if (op.kind == Operand::Mem && !isConstant(op.expr)) fail(what + " must be a constant, not an address");
        int64_t v = 0;
        for (const auto &s : op.expr) {
            int64_t part = s.kind == SylKind::Group ? signedGroup(s.group) : static_cast<int64_t>(resolveConst(s));
            v += s.sign == '-' ? -part : part;
        }
        return v;
    }

    int64_t signedGroup(const std::vector<Syllable> &syls) {
        int64_t v = 0;
        for (const auto &s : syls) {
            int64_t part = s.kind == SylKind::Group ? signedGroup(s.group) : static_cast<int64_t>(resolveConst(s));
            v += s.sign == '-' ? -part : part;
        }
        return v;
    }

    uint32_t resolveConst(const Syllable &s) {
        bool ext = false, local = false;
        return resolveSyllable(s, &ext, &local, nullptr, nullptr);
    }

    int64_t constantIn(const Operand &op, int64_t lo, int64_t hi, const std::string &what) {
        int64_t v = constantValue(op, what);
        if (stage_ == 2 && (v < lo || v > hi)) {
            fail(what + " " + std::to_string(v) + " out of " + std::to_string(lo) + ".." + std::to_string(hi));
        }
        return v;
    }

    int64_t dataConstant(const std::vector<Syllable> &e, int64_t lo, int64_t hi, const std::string &dir) {
        Operand op;
        op.kind = isNumeric(e) ? Operand::Imm : Operand::Mem;
        op.expr = e;
        return constantIn(op, lo, hi, "'" + dir + "' value");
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

    void emitR(uint32_t opcode, uint32_t rs, uint32_t rt, uint32_t rd, uint32_t shamt, uint32_t funct) {
        emit32((opcode << 26) | (rs << 21) | (rt << 16) | (rd << 11) | (shamt << 6) | funct);
    }
    void emitI(uint32_t opcode, uint32_t rs, uint32_t rt, uint16_t imm) {
        emit32((opcode << 26) | (rs << 21) | (rt << 16) | imm);
    }

    // --- operand helpers -------------------------------------------------
    static void arity(const std::vector<Operand> &ops, size_t lo, size_t hi, const std::string &mnemonic) {
        if (ops.size() >= lo && ops.size() <= hi) return;
        std::string n = lo == hi ? std::to_string(lo) : std::to_string(lo) + " or " + std::to_string(hi);
        fail("'" + mnemonic + "' takes " + n + " operand" + (hi == 1 ? "" : "s") + ", not " +
             std::to_string(ops.size()));
    }

    static uint32_t reg(const Operand &op, const std::string &mnemonic) {
        if (op.kind != Operand::Reg) fail("'" + mnemonic + "' operand must be a register");
        return static_cast<uint32_t>(op.reg);
    }

    // `disp(base)`: returns base, sets disp (a constant in -32768..32767).
    uint32_t based(const Operand &op, const std::string &mnemonic, uint16_t *disp) {
        if (op.kind != Operand::Based) fail("'" + mnemonic + "' needs a memory operand 'disp(base)'");
        int64_t v = 0;
        if (!op.expr.empty()) {
            Operand d;
            d.kind = isNumeric(op.expr) ? Operand::Imm : Operand::Mem;
            d.expr = op.expr;
            v = constantIn(d, -32768, 32767, "displacement");
        }
        *disp = static_cast<uint16_t>(static_cast<int16_t>(v));
        return static_cast<uint32_t>(op.reg);
    }

    // A branch's 16-bit word displacement from the delay slot to `target`.
    uint16_t branchOffset(const Operand &target, const std::string &mnemonic) {
        if (target.kind != Operand::Mem) fail("'" + mnemonic + "' target must be a label");
        std::string externalName;
        bool shift = false;
        uint32_t addr = evalExpr(target.expr, &externalName, &shift);
        if (stage_ == 1) return 0;
        if (!externalName.empty()) {
            fail("'" + mnemonic + "' target '" + externalName + "' must be defined in the same object");
        }
        int64_t delta = static_cast<int64_t>(addr) - static_cast<int64_t>(orgBase_ + offset_ + 4);
        if (delta % 4 != 0) fail("'" + mnemonic + "' target isn't word-aligned");
        int64_t words = delta / 4;
        if (words < -32768 || words > 32767) fail("'" + mnemonic + "' target out of 16-bit branch range");
        return static_cast<uint16_t>(static_cast<int16_t>(words));
    }

    void encodeJump(uint32_t opcode, const Operand &target, const std::string &mnemonic) {
        if (target.kind == Operand::Imm) {
            int64_t v = constantValue(target, "jump target");
            if (v < 0 || v > 0xFFFFFFFFll || (v & 3) != 0) fail("'" + mnemonic + "' target must be a word address");
            checkJumpRegion(static_cast<uint32_t>(v), mnemonic);
            emit32((opcode << 26) | ((static_cast<uint32_t>(v) >> 2) & 0x03FFFFFFu));
            return;
        }
        if (target.kind != Operand::Mem) fail("'" + mnemonic + "' target must be a label or an address");
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t addr = evalExpr(target.expr, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if ((addr & 3u) != 0) fail("'" + mnemonic + "' target isn't word-aligned");
            if (allowExternal_) {
                if (needsBaseShift) relocations_.push_back({offset_, "..", kMipsRelocJump});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName, kMipsRelocJump});
            } else {
                checkJumpRegion(addr, mnemonic);
            }
        }
        emit32((opcode << 26) | ((addr >> 2) & 0x03FFFFFFu));
    }

    // J/JAL keep the delay slot's top four address bits.
    void checkJumpRegion(uint32_t addr, const std::string &mnemonic) {
        if (stage_ != 2 || allowExternal_) return;
        uint32_t slot = orgBase_ + offset_ + 4;
        if ((slot & 0xF0000000u) != (addr & 0xF0000000u)) {
            fail("'" + mnemonic + "' target is outside the current 256 MB region");
        }
    }

    // ORI/LUI immediate: a constant, or (Mem) a label's low/high address half with a relocation.
    uint16_t hiLoImmediate(const Operand &op, bool hi, uint16_t relocKind, const std::string &mnemonic) {
        if (op.kind == Operand::Mem && !isConstant(op.expr)) {
            std::string externalName;
            bool needsBaseShift = false;
            uint32_t full = evalExpr(op.expr, &externalName, &needsBaseShift);
            if (stage_ == 2 && allowExternal_) {
                if (needsBaseShift) relocations_.push_back({offset_, "..", relocKind});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName, relocKind});
            }
            return static_cast<uint16_t>(hi ? (full >> 16) : (full & 0xFFFFu));
        }
        return static_cast<uint16_t>(constantIn(op, 0, 65535, "'" + mnemonic + "' immediate"));
    }

    // In an object file the linker patches LUI's high half using the paired ORI 4 bytes later.
    void requireLoPair(const Operand &hiOp, uint32_t rt, const Line *next) {
        if (!allowExternal_ || hiOp.kind != Operand::Mem || isConstant(hiOp.expr)) return;
        bool ok = next != nullptr && next->kind == Line::Instr && next->labels.empty() && next->mnemonic == "ori" &&
                  next->operands.size() == 3 && next->operands[1].kind == Operand::Reg &&
                  static_cast<uint32_t>(next->operands[1].reg) == rt && next->operands[2].kind == Operand::Mem &&
                  sameExpr(next->operands[2].expr, hiOp.expr);
        if (!ok) {
            fail("in an object file, 'lui reg,symbol' must be immediately followed by 'ori reg2,reg,symbol' "
                 "for the same symbol (or use 'la')");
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

    // --- pseudo-instructions ---------------------------------------------
    bool encodePseudo(const std::string &mnemonic, const std::vector<Operand> &ops) {
        if (mnemonic == "nop") {
            arity(ops, 0, 0, mnemonic);
            emit32(0);
            return true;
        }
        if (mnemonic == "move" || mnemonic == "not" || mnemonic == "neg" || mnemonic == "negu") {
            arity(ops, 2, 2, mnemonic);
            uint32_t rd = reg(ops[0], mnemonic), rs = reg(ops[1], mnemonic);
            if (mnemonic == "move") emitR(0, rs, 0, rd, 0, 0x25);
            if (mnemonic == "not") emitR(0, rs, 0, rd, 0, 0x27);
            if (mnemonic == "neg") emitR(0, 0, rs, rd, 0, 0x22);
            if (mnemonic == "negu") emitR(0, 0, rs, rd, 0, 0x23);
            return true;
        }
        if (mnemonic == "li") {
            arity(ops, 2, 2, mnemonic);
            uint32_t rt = reg(ops[0], mnemonic);
            if (ops[1].kind != Operand::Imm) fail("'li' needs a numeric constant (use 'la' for an address)");
            int64_t v = constantIn(ops[1], -2147483648ll, 4294967295ll, "'li' value");
            uint32_t u = static_cast<uint32_t>(v);
            if (v >= -32768 && v <= 32767) {
                emitI(0x09, 0, rt, static_cast<uint16_t>(u & 0xFFFFu));
            } else if (v >= 0 && v <= 65535) {
                emitI(0x0D, 0, rt, static_cast<uint16_t>(u));
            } else {
                emitI(0x0F, 0, rt, static_cast<uint16_t>(u >> 16));
                if ((u & 0xFFFFu) != 0) emitI(0x0D, rt, rt, static_cast<uint16_t>(u & 0xFFFFu));
            }
            return true;
        }
        if (mnemonic == "la") {
            arity(ops, 2, 2, mnemonic);
            uint32_t rt = reg(ops[0], mnemonic);
            if (ops[1].kind != Operand::Mem) fail("'la' needs a label or address expression");
            emitI(0x0F, 0, rt, hiLoImmediate(ops[1], true, kMipsRelocHi, mnemonic));
            emitI(0x0D, rt, rt, hiLoImmediate(ops[1], false, kMipsRelocLo, mnemonic));
            return true;
        }
        if (mnemonic == "b" || mnemonic == "bal") {
            arity(ops, 1, 1, mnemonic);
            uint16_t off = branchOffset(ops[0], mnemonic);
            if (mnemonic == "b") emitI(0x04, 0, 0, off);
            else emitI(0x01, 0, 0x11, off);
            return true;
        }
        if (mnemonic == "beqz" || mnemonic == "bnez") {
            arity(ops, 2, 2, mnemonic);
            uint32_t rs = reg(ops[0], mnemonic);
            emitI(mnemonic == "beqz" ? 0x04 : 0x05, rs, 0, branchOffset(ops[1], mnemonic));
            return true;
        }
        // rcc dialect loads/stores (what MipsCodegen.cpp emits): `ldind base,rt[,disp]`.
        static const std::unordered_map<std::string, uint8_t> dialect = {
            {"ldind", 0x23},  {"ldindb", 0x20}, {"ldindbu", 0x24}, {"ldindh", 0x21},
            {"ldindhu", 0x25}, {"stind", 0x2B}, {"stindb", 0x28},  {"stindh", 0x29},
        };
        if (auto it = dialect.find(mnemonic); it != dialect.end()) {
            arity(ops, 2, 3, mnemonic);
            uint32_t base = reg(ops[0], mnemonic), rt = reg(ops[1], mnemonic);
            int64_t disp = ops.size() > 2 ? constantIn(ops[2], -32768, 32767, "displacement") : 0;
            emitI(it->second, base, rt, static_cast<uint16_t>(static_cast<int16_t>(disp)));
            return true;
        }
        return false;
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops, const Line *next) {
        if (encodePseudo(mnemonic, ops)) return;
        auto it = instrTable().find(mnemonic);
        if (it == instrTable().end()) fail("unknown instruction '" + mnemonic + "'");
        const InstrSpec &spec = it->second;
        uint32_t op = spec.opcode, fn = spec.function;
        switch (spec.shape) {
            case Shape::R3: {
                arity(ops, 3, 3, mnemonic);
                emitR(0, reg(ops[1], mnemonic), reg(ops[2], mnemonic), reg(ops[0], mnemonic), 0, fn);
                return;
            }
            case Shape::ShiftV: {
                arity(ops, 3, 3, mnemonic);
                emitR(0, reg(ops[2], mnemonic), reg(ops[1], mnemonic), reg(ops[0], mnemonic), 0, fn);
                return;
            }
            case Shape::ShiftI: {
                arity(ops, 3, 3, mnemonic);
                uint32_t rd = reg(ops[0], mnemonic), rt = reg(ops[1], mnemonic);
                uint32_t sa = static_cast<uint32_t>(constantIn(ops[2], 0, 31, "shift amount"));
                emitR(0, 0, rt, rd, sa & 0x1Fu, fn);
                return;
            }
            case Shape::MulDiv: {
                arity(ops, 2, 2, mnemonic);
                emitR(0, reg(ops[0], mnemonic), reg(ops[1], mnemonic), 0, 0, fn);
                return;
            }
            case Shape::MoveFrom: {
                arity(ops, 1, 1, mnemonic);
                emitR(0, 0, 0, reg(ops[0], mnemonic), 0, fn);
                return;
            }
            case Shape::MoveTo:
            case Shape::Jr: {
                arity(ops, 1, 1, mnemonic);
                emitR(0, reg(ops[0], mnemonic), 0, 0, 0, fn);
                return;
            }
            case Shape::Jalr: {
                arity(ops, 1, 2, mnemonic);
                uint32_t rd = ops.size() == 2 ? reg(ops[0], mnemonic) : 31;
                uint32_t rs = reg(ops.back(), mnemonic);
                if (rd == rs) fail("'jalr' with rd == rs isn't restartable; use different registers");
                emitR(0, rs, 0, rd, 0, fn);
                return;
            }
            case Shape::Syscall: {
                arity(ops, 0, 1, mnemonic);
                uint32_t code = ops.empty() ? 0 : static_cast<uint32_t>(constantIn(ops[0], 0, 0xFFFFF, "code"));
                emit32((code << 6) | fn);
                return;
            }
            case Shape::Break: {
                arity(ops, 0, 2, mnemonic);
                uint32_t hi = ops.empty() ? 0 : static_cast<uint32_t>(constantIn(ops[0], 0, 1023, "code"));
                uint32_t lo = ops.size() < 2 ? 0 : static_cast<uint32_t>(constantIn(ops[1], 0, 1023, "code"));
                emit32((hi << 16) | (lo << 6) | fn);
                return;
            }
            case Shape::NoOperand: {
                arity(ops, 0, 0, mnemonic);
                if (op == 0x10) emit32((0x10u << 26) | (1u << 25) | fn);  // COP0 with CO bit
                else emit32(fn);
                return;
            }
            case Shape::Trap: {
                arity(ops, 2, 3, mnemonic);
                uint32_t code = ops.size() < 3 ? 0 : static_cast<uint32_t>(constantIn(ops[2], 0, 1023, "code"));
                emit32((reg(ops[0], mnemonic) << 21) | (reg(ops[1], mnemonic) << 16) | (code << 6) | fn);
                return;
            }
            case Shape::TrapImm: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rs = reg(ops[0], mnemonic);
                int64_t v = constantIn(ops[1], -32768, 32767, "'" + mnemonic + "' immediate");
                emitI(op, rs, fn, static_cast<uint16_t>(static_cast<int16_t>(v)));
                return;
            }
            case Shape::ImmSigned: {
                arity(ops, 3, 3, mnemonic);
                uint32_t rt = reg(ops[0], mnemonic), rs = reg(ops[1], mnemonic);
                int64_t v = constantIn(ops[2], -32768, 32767, "'" + mnemonic + "' immediate");
                emitI(op, rs, rt, static_cast<uint16_t>(static_cast<int16_t>(v)));
                return;
            }
            case Shape::ImmUnsigned: {
                arity(ops, 3, 3, mnemonic);
                uint32_t rt = reg(ops[0], mnemonic), rs = reg(ops[1], mnemonic);
                if (mnemonic == "ori") {
                    emitI(op, rs, rt, hiLoImmediate(ops[2], false, kMipsRelocLo, mnemonic));
                } else {
                    emitI(op, rs, rt, static_cast<uint16_t>(constantIn(ops[2], 0, 65535, "'" + mnemonic + "' immediate")));
                }
                return;
            }
            case Shape::Lui: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rt = reg(ops[0], mnemonic);
                requireLoPair(ops[1], rt, next);
                emitI(op, 0, rt, hiLoImmediate(ops[1], true, kMipsRelocHi, mnemonic));
                return;
            }
            case Shape::Mem: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rt = reg(ops[0], mnemonic);
                uint16_t disp = 0;
                uint32_t base = based(ops[1], mnemonic, &disp);
                emitI(op, base, rt, disp);
                return;
            }
            case Shape::Cache: {
                arity(ops, 2, 2, mnemonic);
                uint32_t cop = static_cast<uint32_t>(constantIn(ops[0], 0, 31, "cache operation"));
                uint16_t disp = 0;
                uint32_t base = based(ops[1], mnemonic, &disp);
                emitI(op, base, cop, disp);
                return;
            }
            case Shape::Branch2: {
                arity(ops, 3, 3, mnemonic);
                uint32_t rs = reg(ops[0], mnemonic), rt = reg(ops[1], mnemonic);
                emitI(op, rs, rt, branchOffset(ops[2], mnemonic));
                return;
            }
            case Shape::Branch1: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rs = reg(ops[0], mnemonic);
                emitI(op, rs, 0, branchOffset(ops[1], mnemonic));
                return;
            }
            case Shape::BranchRegimm: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rs = reg(ops[0], mnemonic);
                emitI(op, rs, fn, branchOffset(ops[1], mnemonic));
                return;
            }
            case Shape::Jump: {
                arity(ops, 1, 1, mnemonic);
                encodeJump(op, ops[0], mnemonic);
                return;
            }
            case Shape::Cop0Move: {
                arity(ops, 2, 2, mnemonic);
                uint32_t rt = reg(ops[0], mnemonic);
                uint32_t rd = ops[1].kind == Operand::Reg
                                  ? static_cast<uint32_t>(ops[1].reg)
                                  : static_cast<uint32_t>(constantIn(ops[1], 0, 31, "CP0 register"));
                emitR(op, fn, rt, rd, 0, 0);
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
    std::string prevBranch_;  // the transfer whose delay slot the next instruction occupies
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kMipsCoffMachine;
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

std::string assembleMips(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleMipsDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleMipsObject(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
