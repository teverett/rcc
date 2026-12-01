#include "ArmMAssembler.h"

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
    explicit AsmError(const std::string &m) : std::runtime_error("ArmMAssembler: " + m), msg(m) {}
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
    enum Kind { None, Equate, Org, RamOrg, Ram, Dw, Db, Dh, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;  // Equate/Org/RamOrg/Ram (1), Dw/Db/Dh (N)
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
    if (mnemonic == "org" || mnemonic == "ramorg" || mnemonic == "ram") {
        line.kind = mnemonic == "org" ? Line::Org : mnemonic == "ramorg" ? Line::RamOrg : Line::Ram;
        line.mnemonic = mnemonic;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("'" + mnemonic + "' needs a plain " + (mnemonic == "ram" ? "byte count" : "address") + " operand");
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

// --- Instruction table (ARM DDI 0403E, chapter A5 encoding tables) ---------------

enum class Kind {
    Logical, AddSub, AddW, Rsb, Neg, Mov, Mvn, Test, Shift, Rrx, Adr, MovW, MovT,
    Mul, Mla, MulLong, Div, Sat, Bfx, Bfc, Bfi, Extend, Rev, Clz,
    LdSt, LdStT, Preload, Dual, Ldrex, Strex, Clrex, Table, Block, Push, Pop,
    Branch, Bl, Bx, Blx, Cbz, It, Hint, Dbg, Barrier, Svc, Bkpt, Udf, Cps, Mrs, Msr,
    Cdp, McrMrc, McrrMrrc, LdcStc,
};

struct Spec {
    Kind kind;
    uint32_t a = 0;  // per-kind primary opcode/selector
    uint32_t b = 0;  // per-kind secondary opcode
    bool allowS = false;
    bool uncond = false;  // never conditional: no suffix, not allowed inside an IT block
    std::string pattern;  // IT: the then/else pattern after the first instruction
};

using Table = std::unordered_map<std::string, Spec>;

constexpr uint32_t kNone = 0xFFFFFFFFu;

// Load/store single descriptors: 16-bit immediate/register opcodes and the 32-bit imm12 opcode
// (the imm8/register/literal forms clear bit 7 of it).
struct LdStDesc {
    bool load;
    uint32_t size;
    bool sign;
    uint32_t narrowImm;  // kNone if no 16-bit immediate form
    uint32_t narrowReg;
    uint32_t wide12;
};

const LdStDesc kLdSt[] = {
    {true, 4, false, 0x6800, 0x5800, 0xF8D0},   // ldr
    {true, 1, false, 0x7800, 0x5C00, 0xF890},   // ldrb
    {true, 2, false, 0x8800, 0x5A00, 0xF8B0},   // ldrh
    {true, 1, true, kNone, 0x5600, 0xF990},     // ldrsb
    {true, 2, true, kNone, 0x5E00, 0xF9B0},     // ldrsh
    {false, 4, false, 0x6000, 0x5000, 0xF8C0},  // str
    {false, 1, false, 0x7000, 0x5400, 0xF880},  // strb
    {false, 2, false, 0x8000, 0x5200, 0xF8A0},  // strh
};

const Table &instructionTable() {
    static const Table table = [] {
        Table t;
        auto c = [&t](const std::string &m, Kind k, uint32_t a = 0, uint32_t b = 0, bool s = false) {
            t[m] = {k, a, b, s, false, ""};
        };
        auto u = [&t](const std::string &m, Kind k, uint32_t a = 0, uint32_t b = 0) { t[m] = {k, a, b, false, true, ""}; };

        // Logical/carry data processing: a = 32-bit op (hw1 bits 8:5), b = 16-bit ALU op or kNone.
        c("and", Kind::Logical, 0x0, 0x0, true);
        c("bic", Kind::Logical, 0x1, 0xE, true);
        c("orr", Kind::Logical, 0x2, 0xC, true);
        c("orn", Kind::Logical, 0x3, kNone, true);
        c("eor", Kind::Logical, 0x4, 0x1, true);
        c("adc", Kind::Logical, 0xA, 0x5, true);
        c("sbc", Kind::Logical, 0xB, 0x6, true);
        c("add", Kind::AddSub, 0, 0, true);
        c("sub", Kind::AddSub, 1, 0, true);
        c("addw", Kind::AddW, 0);
        c("subw", Kind::AddW, 1);
        c("rsb", Kind::Rsb, 0, 0, true);
        c("neg", Kind::Neg, 0, 0, true);
        c("mov", Kind::Mov, 0, 0, true);
        c("mvn", Kind::Mvn, 0, 0, true);
        c("tst", Kind::Test, 0x0, 0x8);
        c("teq", Kind::Test, 0x4, kNone);
        c("cmn", Kind::Test, 0x8, 0xB);
        c("cmp", Kind::Test, 0xD, 0xA);
        // Shifts: a = shift type, b = 16-bit register-shift ALU op.
        c("lsl", Kind::Shift, 0, 0x2, true);
        c("lsr", Kind::Shift, 1, 0x3, true);
        c("asr", Kind::Shift, 2, 0x4, true);
        c("ror", Kind::Shift, 3, 0x7, true);
        c("rrx", Kind::Rrx, 0, 0, true);
        c("adr", Kind::Adr);
        c("movw", Kind::MovW);
        c("movt", Kind::MovT);

        c("mul", Kind::Mul, 0, 0, true);
        c("mla", Kind::Mla, 0x0000);
        c("mls", Kind::Mla, 0x0010);
        c("smull", Kind::MulLong, 0xFB80);
        c("umull", Kind::MulLong, 0xFBA0);
        c("smlal", Kind::MulLong, 0xFBC0);
        c("umlal", Kind::MulLong, 0xFBE0);
        c("sdiv", Kind::Div, 0xFB90);
        c("udiv", Kind::Div, 0xFBB0);
        c("ssat", Kind::Sat, 0xF300);
        c("usat", Kind::Sat, 0xF380);
        c("sbfx", Kind::Bfx, 0xF340);
        c("ubfx", Kind::Bfx, 0xF3C0);
        c("bfc", Kind::Bfc);
        c("bfi", Kind::Bfi);
        // Extends: a = 16-bit opcode, b = 32-bit hw1.
        c("sxth", Kind::Extend, 0xB200, 0xFA0F);
        c("sxtb", Kind::Extend, 0xB240, 0xFA4F);
        c("uxth", Kind::Extend, 0xB280, 0xFA1F);
        c("uxtb", Kind::Extend, 0xB2C0, 0xFA5F);
        // Byte reversal: a = 16-bit opcode or kNone, b = 32-bit hw2 opcode.
        c("rev", Kind::Rev, 0xBA00, 0xF080);
        c("rev16", Kind::Rev, 0xBA40, 0xF090);
        c("revsh", Kind::Rev, 0xBAC0, 0xF0B0);
        c("rbit", Kind::Rev, kNone, 0xF0A0);
        c("clz", Kind::Clz);

        // Loads/stores: a = index into kLdSt.
        const char *ldst[] = {"ldr", "ldrb", "ldrh", "ldrsb", "ldrsh", "str", "strb", "strh"};
        for (uint32_t i = 0; i < 8; i++) {
            c(ldst[i], Kind::LdSt, i);
            c(std::string(ldst[i]) + "t", Kind::LdStT, i);
        }
        c("pld", Kind::Preload, 0xF890);
        c("pli", Kind::Preload, 0xF990);
        c("ldrd", Kind::Dual, 1);
        c("strd", Kind::Dual, 0);
        c("ldrex", Kind::Ldrex, 4);
        c("ldrexb", Kind::Ldrex, 1);
        c("ldrexh", Kind::Ldrex, 2);
        c("strex", Kind::Strex, 4);
        c("strexb", Kind::Strex, 1);
        c("strexh", Kind::Strex, 2);
        c("clrex", Kind::Clrex);
        c("tbb", Kind::Table, 0);
        c("tbh", Kind::Table, 1);
        // Block transfers: a = load, b = decrement-before.
        for (const char *m : {"ldm", "ldmia", "ldmfd"}) c(m, Kind::Block, 1, 0);
        for (const char *m : {"ldmdb", "ldmea"}) c(m, Kind::Block, 1, 1);
        for (const char *m : {"stm", "stmia", "stmea"}) c(m, Kind::Block, 0, 0);
        for (const char *m : {"stmdb", "stmfd"}) c(m, Kind::Block, 0, 1);
        c("push", Kind::Push);
        c("pop", Kind::Pop);

        c("b", Kind::Branch);
        c("bl", Kind::Bl);
        c("bx", Kind::Bx);
        c("blx", Kind::Blx);
        u("cbz", Kind::Cbz, 0xB100);
        u("cbnz", Kind::Cbz, 0xB900);
        for (const char *p : {"", "t", "e", "tt", "te", "et", "ee", "ttt", "tte", "tet", "tee", "ett", "ete", "eet",
                              "eee"}) {
            t[std::string("it") + p] = {Kind::It, 0, 0, false, true, p};
        }
        c("nop", Kind::Hint, 0);
        c("yield", Kind::Hint, 1);
        c("wfe", Kind::Hint, 2);
        c("wfi", Kind::Hint, 3);
        c("sev", Kind::Hint, 4);
        c("dbg", Kind::Dbg);
        c("dsb", Kind::Barrier, 0x8F40);
        c("dmb", Kind::Barrier, 0x8F50);
        c("isb", Kind::Barrier, 0x8F60);
        c("svc", Kind::Svc);
        u("bkpt", Kind::Bkpt);
        u("udf", Kind::Udf);
        u("cpsie", Kind::Cps, 0);
        u("cpsid", Kind::Cps, 1);
        c("mrs", Kind::Mrs);
        c("msr", Kind::Msr);

        // Coprocessor: a = hw1 base.
        c("cdp", Kind::Cdp, 0xEE00);
        c("cdp2", Kind::Cdp, 0xFE00);
        c("mcr", Kind::McrMrc, 0xEE00);
        c("mrc", Kind::McrMrc, 0xEE10);
        c("mcr2", Kind::McrMrc, 0xFE00);
        c("mrc2", Kind::McrMrc, 0xFE10);
        c("mcrr", Kind::McrrMrrc, 0xEC40);
        c("mrrc", Kind::McrrMrrc, 0xEC50);
        c("mcrr2", Kind::McrrMrrc, 0xFC40);
        c("mrrc2", Kind::McrrMrrc, 0xFC50);
        c("stc", Kind::LdcStc, 0xEC00);
        c("ldc", Kind::LdcStc, 0xEC10);
        c("stcl", Kind::LdcStc, 0xEC40);
        c("ldcl", Kind::LdcStc, 0xEC50);
        c("stc2", Kind::LdcStc, 0xFC00);
        c("ldc2", Kind::LdcStc, 0xFC10);
        c("stc2l", Kind::LdcStc, 0xFC40);
        c("ldc2l", Kind::LdcStc, 0xFC50);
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

std::string condName(int cc) {
    static const char *names[] = {"eq", "ne", "hs", "lo", "mi", "pl", "vs", "vc",
                                  "hi", "ls", "ge", "lt", "gt", "le", "al"};
    return cc >= 0 && cc < 15 ? names[cc] : "?";
}

// Instructions outside the ARMv7-M profile this target models, named so the error says why.
std::string outOfProfile(const std::string &m) {
    static const std::unordered_set<std::string> dsp = [] {
        std::unordered_set<std::string> s = {
            "qadd", "qsub", "qdadd", "qdsub", "sel", "pkhbt", "pkhtb", "ssat16", "usat16", "usad8", "usada8",
            "sxtab", "sxtah", "sxtab16", "sxtb16", "uxtab", "uxtah", "uxtab16", "uxtb16", "umaal",
            "smlad", "smladx", "smlsd", "smlsdx", "smuad", "smuadx", "smusd", "smusdx", "smlald", "smlaldx",
            "smlsld", "smlsldx", "smmla", "smmlar", "smmls", "smmlsr", "smmul", "smmulr",
            "smlawb", "smlawt", "smulwb", "smulwt",
        };
        for (const char *xy : {"bb", "bt", "tb", "tt"}) {
            s.insert(std::string("smla") + xy);
            s.insert(std::string("smlal") + xy);
            s.insert(std::string("smul") + xy);
        }
        for (const char *p : {"s", "q", "sh", "u", "uq", "uh"}) {
            for (const char *o : {"add16", "asx", "sax", "sub16", "add8", "sub8"}) s.insert(std::string(p) + o);
        }
        return s;
    }();
    static const std::unordered_set<std::string> armOnly = {
        "setend", "rfe", "rfeia", "rfeib", "rfeda", "rfedb", "srs", "srsia", "srsib", "srsda", "srsdb", "smc",
        "hvc", "eret", "swp", "swpb", "ldrexd", "strexd", "bxj", "pldw", "cps", "rsc", "ldmib", "ldmda",
        "stmib", "stmda",
    };
    std::string base = m;
    size_t dot = base.find('.');
    if (dot != std::string::npos) base = base.substr(0, dot);
    std::vector<std::string> candidates{base};
    if (base.size() > 2 && condCode(base.substr(base.size() - 2)) >= 0) candidates.push_back(base.substr(0, base.size() - 2));
    for (const auto &b : candidates) {
        if (dsp.count(b)) {
            return "'" + b + "' is part of the ARMv7E-M DSP extension, which this ARMv7-M target doesn't include";
        }
        if (armOnly.count(b)) {
            return "'" + b + "' isn't an ARMv7-M instruction (it belongs to the A/R profiles or ARM state)";
        }
    }
    if (base.size() > 1 && base[0] == 'v') {
        return "'" + base + "' is a floating-point/SIMD instruction, which this ARMv7-M target doesn't include";
    }
    return "";
}

struct Decoded {
    const Spec *spec = nullptr;
    std::string base;
    bool s = false;
    int cond = -1;  // -1: no condition suffix
    char qual = 0;  // 'w', 'n' or 0
};

// Splits a UAL mnemonic into base + optional `s` + optional condition + optional `.w`/`.n`,
// preferring the longest base whose remaining suffix is valid for it.
Decoded decodeMnemonic(const std::string &full) {
    std::string m = full;
    char qual = 0;
    if (m.size() > 2 && m[m.size() - 2] == '.') {
        char q = m.back();
        if (q != 'w' && q != 'n') fail("unknown width qualifier '." + std::string(1, q) + "' on '" + full + "' (expected .w or .n)");
        qual = q;
        m = m.substr(0, m.size() - 2);
    }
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
        d.qual = qual;
        if (spec.allowS && !rest.empty() && rest[0] == 's' && (rest.size() == 1 || condCode(rest.substr(1)) >= 0)) {
            d.s = true;
            rest = rest.substr(1);
        }
        if (rest.empty()) return d;
        int cc = condCode(rest);
        if (cc >= 0 && !spec.uncond) {
            d.cond = cc;
            return d;
        }
        if (badBase.empty()) {
            badBase = base;
            badSuffix = rest;
        }
    }
    std::string why = outOfProfile(m);
    if (!why.empty()) fail(why);
    if (!badBase.empty()) {
        const Spec &spec = table.at(badBase);
        if (spec.uncond && condCode(badSuffix) >= 0) fail("'" + badBase + "' can't take a condition code");
        fail("invalid suffix '" + badSuffix + "' on '" + badBase + "' in '" + full + "'");
    }
    fail("unknown instruction '" + full + "'");
}

// A shift operand: `lsl n`/`lsr n`/`asr n`/`ror n`/`rrx`.
struct Shift {
    uint32_t type = 0;
    uint32_t amount = 0;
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

// ThumbExpandImm (A5.3.2) in reverse: the 12-bit i:imm3:imm8 field for `v`, or false if `v` is
// neither a replicated byte pattern nor an 8-bit value with its top bit set rotated right.
bool thumbModImm(uint32_t v, uint32_t &out) {
    uint32_t b0 = v & 0xFF, b1 = (v >> 8) & 0xFF, b2 = (v >> 16) & 0xFF, b3 = v >> 24;
    if (v <= 0xFF) {
        out = v;
        return true;
    }
    if (b1 == 0 && b3 == 0 && b0 == b2) {
        out = 0x100 | b0;
        return true;
    }
    if (b0 == 0 && b2 == 0 && b1 == b3) {
        out = 0x200 | b1;
        return true;
    }
    if (b0 == b1 && b1 == b2 && b2 == b3) {
        out = 0x300 | b0;
        return true;
    }
    for (uint32_t rot = 8; rot < 32; rot++) {
        uint32_t x = (v << rot) | (v >> (32 - rot));
        if (x >= 0x80 && x <= 0xFF) {
            out = (rot << 7) | (x & 0x7F);
            return true;
        }
    }
    return false;
}

// Places a 12-bit i:imm3:imm8 field into its halfword positions.
uint32_t imm12Hw1(uint32_t imm12) { return ((imm12 >> 11) & 1) << 10; }
uint32_t imm12Hw2(uint32_t imm12) { return (((imm12 >> 8) & 7) << 12) | (imm12 & 0xFF); }

std::string hexStr(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

bool allDigits(const std::string &t) {
    return std::all_of(t.begin(), t.end(), [](char ch) { return std::isdigit(static_cast<unsigned char>(ch)) != 0; });
}

bool isLow(uint32_t r) { return r < 8; }
bool badReg(uint32_t r) { return r == 13 || r == 15; }

int popCount(uint32_t v) {
    int n = 0;
    for (; v; v &= v - 1) n++;
    return n;
}

// M-profile special registers for MRS/MSR (SYSm values, B5.1.1).
int sysReg(const std::string &name) {
    static const std::unordered_map<std::string, int> regs = {
        {"apsr", 0},     {"iapsr", 1},     {"eapsr", 2},       {"xpsr", 3},          {"ipsr", 5},
        {"epsr", 6},     {"iepsr", 7},     {"msp", 8},         {"psp", 9},           {"primask", 16},
        {"basepri", 17}, {"basepri_max", 18}, {"faultmask", 19}, {"control", 20},
    };
    auto it = regs.find(name);
    return it == regs.end() ? -1 : it->second;
}

// --- Two-pass assembly ----------------------------------------------------
// Stage 1 repeats until every label settles: label-relative instructions start in their 16-bit
// form and are marked wide (permanently, so the layout only grows) once a pass finds the
// target out of range or undefined. Stage 2 then emits with the settled layout.
class Assembler {
   public:
    Assembler(bool allowExternal, const ArmMDialect &dialect) : allowExternal_(allowExternal), dialect_(dialect) {}

    void run(const std::vector<Line> &lines) {
        wide_.assign(lines.size(), 0);
        stage_ = 1;
        for (iter_ = 0; iter_ < 64; iter_++) {
            auto before = labels_;
            grew_ = false;
            pass(lines);
            if (iter_ > 0 && !grew_ && labels_ == before) break;
        }
        auto settled = labels_;
        stage_ = 2;
        pass(lines);
        if (labels_ != settled) fail("internal: instruction layout didn't settle");
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    uint32_t orgBase() const { return orgBase_; }
    uint32_t ramBase() const { return ramBase_; }
    uint32_t ramSize() const { return ramOffset_; }
    bool isRamLabel(const std::string &name) const { return ramLabels_.count(name) != 0; }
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
        ramOffset_ = 0;
        ramBase_ = 0;
        inRam_ = false;
        itConds_.clear();
        for (size_t i = 0; i < lines.size(); i++) {
            lineIndex_ = i;
            try {
                processLine(lines[i]);
            } catch (const AsmError &e) {
                fail(withSourceLine(lines[i].srcLine, lines[i].text, e.msg));
            }
        }
        if (!itConds_.empty()) fail("IT block is missing its last " + std::to_string(itConds_.size()) + " instruction(s)");
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            if (inRam_) {
                labels_[lbl] = ramBase_ + ramOffset_;
                ramLabels_.insert(lbl);
            } else {
                labels_[lbl] = orgBase_ + offset_;
            }
        }
        if (inRam_ && (line.kind == Line::Dw || line.kind == Line::Db || line.kind == Line::Dh || line.kind == Line::Instr)) {
            fail("'" + (line.kind == Line::Instr ? line.mnemonic : line.text) +
                 "' can't appear after 'ramorg': RAM holds no image bytes (use 'org' to return to flash)");
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                equates_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                inRam_ = false;
                return;
            case Line::RamOrg:
                requireSeparateRam(line);
                ramBase_ = evalConst(line.exprList.at(0));
                ramOffset_ = 0;
                inRam_ = true;
                return;
            case Line::Ram:
                requireSeparateRam(line);
                if (!inRam_) fail("'ram' reserves RAM, so it only follows 'ramorg'");
                ramOffset_ += evalConst(line.exprList.at(0));
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emitWordValue(e);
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

    void requireSeparateRam(const Line &line) {
        if (!dialect_.separateRam) fail("unknown instruction '" + line.mnemonic + "'");
    }

    // A `dw` word; with a relocation kind for it, an address operand is relocated in object mode.
    void emitWordValue(const std::vector<Syllable> &e) {
        std::string ext;
        bool shift = false, dataShift = false;
        uint32_t v = evalExpr(e, &ext, &shift, &dataShift);
        if (stage_ == 2 && allowExternal_ && dialect_.relocateWords) {
            if (shift) relocations_.push_back({offset_, "..", dialect_.relocAbs32});
            if (dataShift) relocations_.push_back({offset_, "..d", dialect_.relocAbs32});
            if (!ext.empty()) relocations_.push_back({offset_, ext, dialect_.relocAbs32});
        }
        emit32(v);
    }

    bool refersToRam(const std::vector<Syllable> &syls) const {
        for (const auto &s : syls) {
            if (s.kind == SylKind::Group && refersToRam(s.group)) return true;
            if (s.kind == SylKind::Symbol && ramLabels_.count(s.text)) return true;
        }
        return false;
    }

    // Once `allowExternal_` is set, any local address reference, not just
    // an external one, needs a relocation: `needsBaseShift` for a flash label, `needsDataShift`
    // for a RAM label.
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr, bool *needsDataShift = nullptr) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool wasExternal = false, wasLocalAddress = false, wasRamAddress = false;
            uint32_t v = resolveSyllable(syl, &wasExternal, &wasLocalAddress, &wasRamAddress, externalName,
                                         needsBaseShift, needsDataShift);
            if (wasExternal && externalName) *externalName = syl.text;
            if (wasLocalAddress && needsBaseShift) *needsBaseShift = true;
            if (wasRamAddress && needsDataShift) *needsDataShift = true;
            if (syl.sign == '-') {
                total -= v;
            } else {
                total += v;
            }
        }
        return total;
    }

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal, bool *wasLocalAddress, bool *wasRamAddress,
                             std::string *externalName, bool *needsBaseShift, bool *needsDataShift) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group, externalName, needsBaseShift, needsDataShift);
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        if (coreReg(toLower(syl.text)) >= 0) fail("register '" + syl.text + "' can't be used as a value here");
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && !equates_.count(syl.text)) {
                if (ramLabels_.count(syl.text)) {
                    *wasRamAddress = true;
                } else {
                    *wasLocalAddress = true;
                }
            }
            return it->second;
        }
        unresolved_ = true;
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
        bool shift = false, dataShift = false;
        uint32_t v = evalExpr(syls, &ext, &shift, &dataShift);
        if (stage_ == 2 && (!ext.empty() || shift || dataShift)) {
            fail("'" + sylText(syls) + "' is an address that needs a relocation this instruction can't carry");
        }
        return v;
    }

    uint32_t here() const { return orgBase_ + offset_; }

    // A label target for a PC-relative field. `resolved` is false while the label is still
    // undefined (a forward reference in the first pass, or an external symbol).
    uint32_t evalTarget(const std::vector<Syllable> &syls, bool &resolved, std::string *externalName = nullptr) {
        if (refersToRam(syls)) fail("'" + sylText(syls) + "' is a RAM address, not code in flash");
        unresolved_ = false;
        std::string ext;
        uint32_t v = evalExpr(syls, &ext);
        if (externalName) *externalName = ext;
        resolved = !unresolved_;
        return v;
    }

    // Picks the 16-bit form of a label-relative instruction while it fits; once it doesn't, the
    // line is marked wide for every later pass.
    bool chooseNarrow(bool fits, bool resolved) {
        if (q_ == 'w') return false;
        if (q_ == 'n') return true;
        if (wide_[lineIndex_]) return false;
        if (!resolved) {
            if (stage_ == 1 && iter_ == 0) return true;
        } else if (fits) {
            return true;
        }
        if (stage_ == 2) fail("internal: '" + mn_ + "' changed size after layout settled");
        wide_[lineIndex_] = 1;
        grew_ = true;
        return false;
    }

    // Range failures depend on label values, which are only final in the second stage; until
    // then a caller with no encoding emits a same-size placeholder.
    void rangeFail(const std::string &msg) {
        if (stage_ == 2) fail(msg);
    }

    void emit32(uint32_t v) {
        for (int i = 0; i < 4; i++) bytes_.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
        offset_ += 4;
    }
    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit16(uint32_t v) {
        bytes_.push_back(static_cast<uint8_t>(v & 0xFF));
        bytes_.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
        offset_ += 2;
    }
    void emitW(uint32_t hw1, uint32_t hw2) {
        if (q_ == 'n') fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        emit16(hw1);
        emit16(hw2);
    }
    void emitN(uint32_t hw) {
        if (q_ == 'w') fail("'" + mn_ + "' has no 32-bit encoding");
        emit16(hw);
    }
    // Whether to take an available 16-bit encoding: always, unless `.w` forces 32 bits.
    bool narrow(bool possible) {
        if (q_ == 'n' && !possible) fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        return possible && q_ != 'w';
    }
    // A 16-bit data-processing instruction sets the flags exactly when outside an IT block.
    bool flagsMatch() const { return s_ != inIT_; }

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

    void noSpPc(uint32_t r, size_t i) {
        if (badReg(r)) fail("'" + mn_ + "' operand " + std::to_string(i + 1) + " can't be sp or pc");
    }
    void noPc(uint32_t r, size_t i) {
        if (r == 15) fail("'" + mn_ + "' operand " + std::to_string(i + 1) + " can't be pc");
    }
    void lowOnly(uint32_t r, size_t i) {
        if (!isLow(r)) fail("'" + mn_ + "' operand " + std::to_string(i + 1) + " must be a low register (r0-r7)");
    }

    bool isImmOperand(const Operand &op) const { return !op.bracketed && plainReg(op) < 0 && !isShiftOperand(op); }

    uint32_t imm(const std::vector<Operand> &ops, size_t i) {
        const Operand &op = ops.at(i);
        if (!isImmOperand(op)) operandFail(i, op, "an immediate");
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

    Shift parseShift(const std::vector<Syllable> &syls, size_t start) {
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
            fail("Thumb has no register-shifted register operand ('" + name + " " + rest[0].text + "')");
        }
        uint32_t amount = evalConst(rest);
        uint32_t lo = sh.type == 0 ? 0 : 1, hi = (sh.type == 1 || sh.type == 2) ? 32 : 31;
        if (amount < lo || amount > hi) {
            rangeFail("'" + name + "' shift amount " + std::to_string(static_cast<int32_t>(amount)) + " is out of range " +
                      std::to_string(lo) + ".." + std::to_string(hi));
            amount = lo;
        }
        sh.amount = amount;
        return sh;
    }

    // Optional shift operand at ops[i]; must be the last operand.
    Shift optShift(const std::vector<Operand> &ops, size_t i) {
        if (ops.size() <= i) return {};
        if (!isShiftOperand(ops[i])) operandFail(i, ops[i], "a shift (lsl/lsr/asr/ror n, rrx)");
        if (ops.size() > i + 1) fail("'" + mn_ + "': too many operands");
        return parseShift(ops[i].expr, 0);
    }

    // hw2 imm3:imm2:type bits of a shifted register.
    static uint32_t shiftBits(const Shift &sh) {
        uint32_t imm5 = sh.amount & 0x1F;
        return ((imm5 >> 2) << 12) | ((imm5 & 3) << 6) | (sh.type << 4);
    }
    static bool noShift(const Shift &sh) { return sh.type == 0 && sh.amount == 0; }

    static std::string plainWord(const Operand &op) {
        if (op.bracketed || op.expr.size() != 1 || op.expr[0].sign != 0 || op.expr[0].kind != SylKind::Symbol) return "";
        return toLower(op.expr[0].text);
    }

    // Splits `rd, rn, src{, shift}` / `rd, src{, shift}` into (rd, rn, index of src).
    void dpOperands(const std::vector<Operand> &ops, uint32_t &rd, uint32_t &rn, size_t &src, const std::string &shape) {
        size_t core = ops.size() - (!ops.empty() && isShiftOperand(ops.back()) ? 1 : 0);
        if (core == 3) {
            rd = reg(ops, 0);
            rn = reg(ops, 1);
            src = 2;
        } else if (core == 2) {
            rd = reg(ops, 0);
            rn = rd;
            src = 1;
        } else {
            fail("'" + mn_ + "' takes '" + shape + "'");
        }
        if (core < ops.size() && plainReg(ops[src]) < 0) fail("'" + mn_ + "': an immediate operand can't be shifted");
    }

    // --- memory operands ---------------------------------------------------
    struct Address {
        bool literal = false;  // a bare label operand
        std::vector<Syllable> target;
        uint32_t rn = 0;
        bool regOffset = false;
        uint32_t rm = 0;
        uint32_t lsl = 0;
        bool explicitShift = false;  // `lsl n` written, even `lsl 0`: only the 32-bit form has it
        int32_t offset = 0;
        bool pre = true, wb = false;
        bool option = false;  // LDC/STC `[rn], option N`
    };

    Address parseAddress(const std::vector<Operand> &ops, size_t i, bool allowReg, bool allowIndex, bool coproc = false) {
        Address a;
        const Operand &op = ops.at(i);
        if (!op.bracketed) {
            if (plainReg(op) >= 0 || isShiftOperand(op)) operandFail(i, op, "an address ('[rn...]' or a label)");
            if (i + 1 != ops.size()) fail("'" + mn_ + "': a PC-relative label operand takes no offset");
            a.literal = true;
            a.target = op.expr;
            a.rn = 15;
            return a;
        }
        if (!op.prefix.empty() && op.prefix != "wb") fail("unknown address prefix '" + op.prefix + "' (expected 'wb')");
        const auto &syls = op.expr;
        if (syls[0].sign != 0 || sylReg(syls[0]) < 0) fail("'" + opText(op) + "' must start with a base register");
        a.rn = static_cast<uint32_t>(sylReg(syls[0]));
        bool inside = syls.size() > 1;
        if (inside) {
            if (syls[1].sign == 0) fail("expected '+' or '-' after the base register in '" + opText(op) + "'");
            if (sylReg(syls[1]) >= 0) {
                if (!allowReg) fail("'" + mn_ + "' has no register-offset form");
                if (syls[1].sign == '-') fail("Thumb has no subtracted register offset ('" + opText(op) + "')");
                a.regOffset = true;
                a.rm = static_cast<uint32_t>(sylReg(syls[1]));
                if (syls.size() > 2) {
                    if (!isShiftWord(syls[2]) || toLower(syls[2].text) != "lsl") {
                        fail("the offset register can only take 'lsl n' in '" + opText(op) + "'");
                    }
                    std::vector<Syllable> rest(syls.begin() + 3, syls.end());
                    if (rest.empty()) fail("'lsl' needs a shift amount");
                    a.lsl = evalConst(rest);
                    a.explicitShift = true;
                    if (a.lsl > 3) rangeFail("offset register shift " + std::to_string(a.lsl) + " is out of range 0..3");
                }
                if (op.prefix == "wb") fail("'" + mn_ + "' has no writeback form with a register offset");
            } else {
                std::vector<Syllable> rest(syls.begin() + 1, syls.end());
                a.offset = static_cast<int32_t>(evalConst(rest));
            }
        }
        if (i + 1 < ops.size()) {
            if (inside || !op.prefix.empty()) fail("a post-indexed address can't also have an offset or 'wb' in its brackets");
            if (!allowIndex) fail("'" + mn_ + "' has no post-indexed form");
            const Operand &off = ops[i + 1];
            if (i + 2 != ops.size()) fail("'" + mn_ + "': too many operands");
            if (off.bracketed || plainReg(off) >= 0 || isShiftOperand(off)) {
                if (!off.bracketed && off.expr.size() == 1 && sylReg(off.expr[0]) >= 0) {
                    fail("Thumb has no post-indexed register offset");
                }
                operandFail(i + 1, off, "a post-index offset");
            }
            if (coproc && sylIs(off.expr[0], "option")) {
                std::vector<Syllable> rest(off.expr.begin() + 1, off.expr.end());
                if (rest.empty()) fail("'option' needs a value");
                uint32_t v = evalConst(rest);
                if (v > 255) rangeFail("coprocessor option " + std::to_string(v) + " is out of range 0..255");
                a.option = true;
                a.offset = static_cast<int32_t>(v & 0xFF);
                return a;
            }
            if (off.expr[0].sign == 0 && off.expr[0].kind == SylKind::Symbol && sylReg(off.expr[0]) >= 0) {
                fail("Thumb has no post-indexed register offset");
            }
            a.offset = static_cast<int32_t>(evalConst(off.expr));
            a.pre = false;
            a.wb = true;
        } else if (op.prefix == "wb") {
            if (!allowIndex) fail("'" + mn_ + "' has no writeback form");
            a.wb = true;
        }
        return a;
    }

    // A label (or [pc+-imm]) operand's offset from Align(PC, 4).
    int64_t literalOffset(const Address &a, bool &resolved) {
        if (!a.literal) {
            resolved = true;
            return a.offset;
        }
        std::string ext;
        uint32_t target = evalTarget(a.target, resolved, &ext);
        if (stage_ == 2 && !ext.empty()) fail("PC-relative reference to external symbol '" + ext + "' isn't supported");
        return static_cast<int64_t>(static_cast<int32_t>(target - ((here() + 4) & ~3u)));
    }

    // --- register lists ---------------------------------------------------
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

    uint32_t regList(const std::vector<Operand> &ops, size_t from) {
        if (from >= ops.size()) fail("'" + mn_ + "' needs at least one register in its list");
        uint32_t bits = 0;
        for (size_t i = from; i < ops.size(); i++) bits |= regListEntry(ops[i], i);
        return bits;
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

    // `[rn]` or `[rn+imm]` for the exclusive loads/stores.
    uint32_t exclusiveAddress(const std::vector<Operand> &ops, size_t i, bool allowOffset, uint32_t &imm8) {
        const Operand &op = ops.at(i);
        if (!op.bracketed || !op.prefix.empty() || op.expr[0].sign != 0 || sylReg(op.expr[0]) < 0) {
            operandFail(i, op, allowOffset ? "'[rn]' or '[rn+imm]'" : "'[rn]' with no offset");
        }
        imm8 = 0;
        if (op.expr.size() > 1) {
            if (!allowOffset) operandFail(i, op, "'[rn]' with no offset");
            if (op.expr[1].sign != '+' || sylReg(op.expr[1]) >= 0) operandFail(i, op, "'[rn]' or '[rn+imm]'");
            std::vector<Syllable> rest(op.expr.begin() + 1, op.expr.end());
            uint32_t v = evalConst(rest);
            if (v > 1020 || (v & 3)) rangeFail("'" + mn_ + "' offset " + std::to_string(static_cast<int32_t>(v)) + " must be a multiple of 4 in 0..1020");
            imm8 = (v >> 2) & 0xFF;
        }
        return static_cast<uint32_t>(sylReg(op.expr[0]));
    }

    // --- encoders ------------------------------------------------------------
    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        mn_ = mnemonic;
        Decoded d = decodeMnemonic(mnemonic);
        const Spec &spec = *d.spec;
        s_ = d.s;
        q_ = d.qual;
        inIT_ = !itConds_.empty();
        bool lastInIT = false;
        bool branchLike = spec.kind == Kind::Branch || spec.kind == Kind::Bl || spec.kind == Kind::Bx ||
                          spec.kind == Kind::Blx || spec.kind == Kind::Table;
        if (inIT_) {
            int want = itConds_.front();
            itConds_.erase(itConds_.begin());
            lastInIT = itConds_.empty();
            if (spec.uncond) fail("'" + d.base + "' can't appear inside an IT block");
            if (d.cond < 0) fail("'" + mnemonic + "' is inside an IT block and needs the condition suffix '" + condName(want) + "'");
            if (d.cond != want) {
                fail("condition '" + condName(d.cond) + "' on '" + mnemonic + "' doesn't match the IT block's '" +
                     condName(want) + "'");
            }
            if (branchLike && !lastInIT) fail("'" + mnemonic + "' must be the last instruction in an IT block");
        } else if (d.cond >= 0 && spec.kind != Kind::Branch) {
            fail("'" + mnemonic + "' has a condition suffix outside an IT block");
        }

        switch (spec.kind) {
            case Kind::Logical:
                encodeLogical(spec, ops);
                return;
            case Kind::AddSub:
                encodeAddSub(spec.a == 1, ops);
                return;
            case Kind::AddW: {
                count(ops, 2, 3, "rd, rn, imm12");
                uint32_t rd = reg(ops, 0), rn = ops.size() == 3 ? reg(ops, 1) : rd;
                uint32_t v = immRange(ops, ops.size() - 1, 0, 4095);
                if (rn == 13) {
                    noPc(rd, 0);
                } else {
                    noSpPc(rd, 0);
                }
                emitW((spec.a ? 0xF2A0u : 0xF200u) | imm12Hw1(v) | rn, imm12Hw2(v) | (rd << 8));
                return;
            }
            case Kind::Rsb:
                encodeRsb(ops);
                return;
            case Kind::Neg: {
                count(ops, 2, 2, "rd, rm");
                std::vector<Operand> rsbOps = ops;
                rsbOps.push_back({false, "", {{0, SylKind::Number, "0", {}}}});
                encodeRsb(rsbOps);
                return;
            }
            case Kind::Mov:
                encodeMov(ops);
                return;
            case Kind::Mvn:
                encodeMvn(ops);
                return;
            case Kind::Test:
                encodeTest(d.base, spec, ops);
                return;
            case Kind::Shift:
                encodeShift(spec, ops);
                return;
            case Kind::Rrx: {
                count(ops, 1, 2, "rd, rm");
                uint32_t rd = reg(ops, 0), rm = reg(ops, ops.size() - 1);
                noSpPc(rd, 0);
                noSpPc(rm, ops.size() - 1);
                emitW(0xEA4F | (s_ ? 0x10u : 0), (rd << 8) | 0x30 | rm);
                return;
            }
            case Kind::Adr:
                encodeAdr(ops);
                return;
            case Kind::MovW:
            case Kind::MovT:
                count(ops, 2, 2, "rd, imm16|label");
                encodeMovWT(spec.kind == Kind::MovT, ops);
                return;
            case Kind::Mul:
                encodeMul(ops);
                return;
            case Kind::Mla: {
                count(ops, 4, 4, "rd, rn, rm, ra");
                uint32_t rd = reg(ops, 0), rn = reg(ops, 1), rm = reg(ops, 2), ra = reg(ops, 3);
                noSpPc(rd, 0);
                noSpPc(rn, 1);
                noSpPc(rm, 2);
                noSpPc(ra, 3);
                emitW(0xFB00 | rn, (ra << 12) | (rd << 8) | spec.a | rm);
                return;
            }
            case Kind::MulLong: {
                count(ops, 4, 4, "rdlo, rdhi, rn, rm");
                uint32_t lo = reg(ops, 0), hi = reg(ops, 1), rn = reg(ops, 2), rm = reg(ops, 3);
                for (size_t i = 0; i < 4; i++) noSpPc(reg(ops, i), i);
                if (lo == hi) fail("'" + mn_ + "' needs two different destination registers");
                emitW(spec.a | rn, (lo << 12) | (hi << 8) | rm);
                return;
            }
            case Kind::Div: {
                count(ops, 2, 3, "rd, rn, rm");
                uint32_t rd = reg(ops, 0), rn = ops.size() == 3 ? reg(ops, 1) : rd, rm = reg(ops, ops.size() - 1);
                for (size_t i = 0; i < ops.size(); i++) noSpPc(reg(ops, i), i);
                emitW(spec.a | rn, 0xF0F0 | (rd << 8) | rm);
                return;
            }
            case Kind::Sat: {
                count(ops, 3, 4, "rd, sat, rn{, lsl n | asr n}");
                bool sgn = d.base == "ssat";
                uint32_t rd = reg(ops, 0), rn = reg(ops, 2);
                uint32_t sat = sgn ? immRange(ops, 1, 1, 32) - 1 : immRange(ops, 1, 0, 31);
                noSpPc(rd, 0);
                noSpPc(rn, 2);
                Shift sh = optShift(ops, 3);
                if (sh.type != 0 && sh.type != 2) operandFail(3, ops[3], "'lsl n' or 'asr n'");
                if (sh.type == 0 && sh.amount > 31) rangeFail("'lsl' shift amount 32 is out of range 0..31");
                if (sh.type == 2 && sh.amount > 31) rangeFail("'asr' shift amount 32 is out of range 1..31");
                uint32_t imm5 = sh.amount & 0x1F;
                emitW(spec.a | (sh.type == 2 ? 0x20u : 0) | rn, ((imm5 >> 2) << 12) | (rd << 8) | ((imm5 & 3) << 6) | sat);
                return;
            }
            case Kind::Bfx: {
                count(ops, 4, 4, "rd, rn, lsb, width");
                uint32_t rd = reg(ops, 0), rn = reg(ops, 1);
                noSpPc(rd, 0);
                noSpPc(rn, 1);
                uint32_t lsb = immRange(ops, 2, 0, 31);
                uint32_t width = immRange(ops, 3, 1, 32 - lsb);
                emitW(spec.a | rn, ((lsb >> 2) << 12) | (rd << 8) | ((lsb & 3) << 6) | (width - 1));
                return;
            }
            case Kind::Bfc:
            case Kind::Bfi: {
                bool bfi = spec.kind == Kind::Bfi;
                count(ops, bfi ? 4 : 3, bfi ? 4 : 3, bfi ? "rd, rn, lsb, width" : "rd, lsb, width");
                uint32_t rd = reg(ops, 0), rn = bfi ? reg(ops, 1) : 15;
                noSpPc(rd, 0);
                if (bfi) noSpPc(rn, 1);
                size_t at = bfi ? 2 : 1;
                uint32_t lsb = immRange(ops, at, 0, 31);
                uint32_t width = immRange(ops, at + 1, 1, 32 - lsb);
                emitW(0xF360 | rn, ((lsb >> 2) << 12) | (rd << 8) | ((lsb & 3) << 6) | (lsb + width - 1));
                return;
            }
            case Kind::Extend: {
                count(ops, 2, 3, "rd, rm{, ror 8|16|24}");
                uint32_t rd = reg(ops, 0), rm = reg(ops, 1);
                uint32_t rot = 0;
                if (ops.size() == 3) {
                    const Operand &op = ops[2];
                    if (!isShiftOperand(op) || toLower(op.expr[0].text) != "ror" || op.expr.size() < 2) {
                        operandFail(2, op, "'ror 8', 'ror 16' or 'ror 24'");
                    }
                    std::vector<Syllable> rest(op.expr.begin() + 1, op.expr.end());
                    uint32_t r = evalConst(rest);
                    if (r != 0 && r != 8 && r != 16 && r != 24) fail("rotation " + std::to_string(r) + " must be 0, 8, 16 or 24");
                    rot = r / 8;
                }
                if (narrow(isLow(rd) && isLow(rm) && rot == 0)) {
                    emit16(spec.a | (rm << 3) | rd);
                    return;
                }
                noSpPc(rd, 0);
                noSpPc(rm, 1);
                emitW(spec.b, 0xF080 | (rd << 8) | (rot << 4) | rm);
                return;
            }
            case Kind::Rev: {
                count(ops, 2, 2, "rd, rm");
                uint32_t rd = reg(ops, 0), rm = reg(ops, 1);
                if (narrow(spec.a != kNone && isLow(rd) && isLow(rm))) {
                    emit16(spec.a | (rm << 3) | rd);
                    return;
                }
                noSpPc(rd, 0);
                noSpPc(rm, 1);
                emitW(0xFA90 | rm, spec.b | (rd << 8) | rm);
                return;
            }
            case Kind::Clz: {
                count(ops, 2, 2, "rd, rm");
                uint32_t rd = reg(ops, 0), rm = reg(ops, 1);
                noSpPc(rd, 0);
                noSpPc(rm, 1);
                emitW(0xFAB0 | rm, 0xF080 | (rd << 8) | rm);
                return;
            }
            case Kind::LdSt:
                encodeLdSt(kLdSt[spec.a], ops);
                return;
            case Kind::LdStT: {
                const LdStDesc &desc = kLdSt[spec.a];
                count(ops, 2, 2, "rt, [rn+imm8]");
                uint32_t rt = reg(ops, 0);
                Address a = parseAddress(ops, 1, false, false);
                if (a.literal || a.rn == 15) fail("'" + mn_ + "' has no PC-relative form");
                if (a.wb) fail("'" + mn_ + "' has no writeback form");
                noSpPc(rt, 0);
                if (a.offset < 0 || a.offset > 255) rangeFail("offset " + std::to_string(a.offset) + " is out of range 0..255");
                emitW((desc.wide12 & ~0x80u) | a.rn, (rt << 12) | 0xE00 | (static_cast<uint32_t>(a.offset) & 0xFF));
                return;
            }
            case Kind::Preload:
                encodePreload(spec.a, ops);
                return;
            case Kind::Dual:
                encodeDual(spec.a == 1, ops);
                return;
            case Kind::Ldrex: {
                count(ops, 2, 2, "rt, [rn]");
                uint32_t rt = reg(ops, 0), imm8 = 0;
                uint32_t rn = exclusiveAddress(ops, 1, spec.a == 4, imm8);
                noSpPc(rt, 0);
                noPc(rn, 1);
                if (spec.a == 4) {
                    emitW(0xE850 | rn, (rt << 12) | 0xF00 | imm8);
                } else {
                    emitW(0xE8D0 | rn, (rt << 12) | (spec.a == 1 ? 0xF4Fu : 0xF5Fu));
                }
                return;
            }
            case Kind::Strex: {
                count(ops, 3, 3, "rd, rt, [rn]");
                uint32_t rd = reg(ops, 0), rt = reg(ops, 1), imm8 = 0;
                uint32_t rn = exclusiveAddress(ops, 2, spec.a == 4, imm8);
                noSpPc(rd, 0);
                noSpPc(rt, 1);
                noPc(rn, 2);
                if (rd == rn || rd == rt) fail("'" + mn_ + "' status register must differ from rt and rn");
                if (spec.a == 4) {
                    emitW(0xE840 | rn, (rt << 12) | (rd << 8) | imm8);
                } else {
                    emitW(0xE8C0 | rn, (rt << 12) | (spec.a == 1 ? 0xF40u : 0xF50u) | rd);
                }
                return;
            }
            case Kind::Clrex:
                count(ops, 0, 0, "no operands");
                emitW(0xF3BF, 0x8F2F);
                return;
            case Kind::Table: {
                count(ops, 1, 1, spec.a ? "[rn+rm lsl 1]" : "[rn+rm]");
                Address a = parseAddress(ops, 0, true, false);
                if (a.literal || !a.regOffset || a.wb || a.lsl != spec.a) {
                    operandFail(0, ops[0], spec.a ? "'[rn+rm lsl 1]'" : "'[rn+rm]'");
                }
                if (a.rn == 13) fail("'" + mn_ + "' base register can't be sp");
                noSpPc(a.rm, 0);
                emitW(0xE8D0 | a.rn, 0xF000 | (spec.a ? 0x10u : 0) | a.rm);
                return;
            }
            case Kind::Block:
                encodeBlock(spec.a == 1, spec.b == 1, ops);
                return;
            case Kind::Push:
            case Kind::Pop:
                encodePushPop(spec.kind == Kind::Push, ops);
                return;
            case Kind::Branch:
                count(ops, 1, 1, "label");
                encodeBranch(inIT_ || d.cond == 14 ? -1 : d.cond, ops[0]);
                return;
            case Kind::Bl: {
                count(ops, 1, 1, "label");
                encodeWideBranch(0xD000, ops[0], false);
                return;
            }
            case Kind::Bx: {
                count(ops, 1, 1, "rm");
                if (plainReg(ops[0]) < 0) operandFail(0, ops[0], "a register (bx takes no label)");
                emitN(0x4700 | (reg(ops, 0) << 3));
                return;
            }
            case Kind::Blx: {
                count(ops, 1, 1, "rm");
                if (plainReg(ops[0]) < 0) {
                    fail("ARMv7-M has no 'blx label' (BLX immediate switches to ARM state, which M-profile lacks); "
                         "use 'bl'");
                }
                uint32_t rm = reg(ops, 0);
                noPc(rm, 0);
                emitN(0x4780 | (rm << 3));
                return;
            }
            case Kind::Cbz: {
                count(ops, 2, 2, "rn, label");
                uint32_t rn = reg(ops, 0);
                lowOnly(rn, 0);
                if (ops[1].bracketed || plainReg(ops[1]) >= 0) operandFail(1, ops[1], "a label");
                bool resolved = false;
                std::string ext;
                uint32_t target = evalTarget(ops[1].expr, resolved, &ext);
                if (stage_ == 2 && !ext.empty()) fail("'" + mn_ + "' can't branch to external symbol '" + ext + "'");
                int64_t off = static_cast<int64_t>(static_cast<int32_t>(target - (here() + 4)));
                if (off < 0 || off > 126) {
                    rangeFail("'" + mn_ + "' target '" + sylText(ops[1].expr) + "' is out of range (0..126 bytes forward)");
                    off = 0;
                }
                uint32_t o = static_cast<uint32_t>(off);
                emitN(spec.a | (((o >> 6) & 1) << 9) | (((o >> 1) & 0x1F) << 3) | rn);
                return;
            }
            case Kind::It:
                encodeIt(spec.pattern, ops);
                return;
            case Kind::Hint:
                count(ops, 0, 0, "no operands");
                if (narrow(true)) {
                    emit16(0xBF00 | (spec.a << 4));
                } else {
                    emitW(0xF3AF, 0x8000 | spec.a);
                }
                return;
            case Kind::Dbg:
                count(ops, 1, 1, "option");
                emitW(0xF3AF, 0x80F0 | immRange(ops, 0, 0, 15));
                return;
            case Kind::Barrier:
                count(ops, 0, 1, "{option}");
                emitW(0xF3BF, spec.a | (ops.empty() ? 0xF : barrierOption(ops[0], d.base)));
                return;
            case Kind::Svc:
                count(ops, 1, 1, "imm8");
                emitN(0xDF00 | immRange(ops, 0, 0, 255));
                return;
            case Kind::Bkpt:
                count(ops, 1, 1, "imm8");
                emitN(0xBE00 | immRange(ops, 0, 0, 255));
                return;
            case Kind::Udf: {
                count(ops, 1, 1, "imm");
                uint32_t v = immRange(ops, 0, 0, 0xFFFF);
                if (narrow(v <= 0xFF)) {
                    emit16(0xDE00 | v);
                } else {
                    emitW(0xF7F0 | (v >> 12), 0xA000 | (v & 0xFFF));
                }
                return;
            }
            case Kind::Cps: {
                count(ops, 1, 1, "i|f|if");
                std::string flags = plainWord(ops[0]);
                uint32_t bits = 0;
                bool ok = !flags.empty();
                for (char ch : flags) {
                    uint32_t bit = ch == 'i' ? 2 : ch == 'f' ? 1 : 0;
                    if (bit == 0 || (bits & bit)) ok = false;
                    bits |= bit;
                }
                if (!ok) operandFail(0, ops[0], "interrupt flags from 'i' and 'f' (ARMv7-M has no 'a' flag or mode change)");
                emitN(0xB660 | (spec.a << 4) | bits);
                return;
            }
            case Kind::Mrs: {
                count(ops, 2, 2, "rd, special register");
                uint32_t rd = reg(ops, 0);
                noSpPc(rd, 0);
                int sys = sysReg(plainWord(ops[1]));
                if (sys < 0) operandFail(1, ops[1], "an M-profile special register (apsr, ipsr, xpsr, msp, psp, primask, basepri, basepri_max, faultmask, control, ...)");
                emitW(0xF3EF, 0x8000 | (rd << 8) | static_cast<uint32_t>(sys));
                return;
            }
            case Kind::Msr: {
                count(ops, 2, 2, "special register, rn");
                std::string name = plainWord(ops[0]);
                size_t us = name.find('_');
                std::string psr = name.substr(0, us);
                std::string fields = us == std::string::npos ? "" : name.substr(us + 1);
                int sys = sysReg(us == std::string::npos ? name : psr);
                bool apsrGroup = sys >= 0 && sys <= 3;
                if (sysReg(name) >= 0) {
                    sys = sysReg(name);
                    fields = "";
                } else if (!(apsrGroup && fields == "nzcvq")) {
                    if (apsrGroup && (fields == "g" || fields == "nzcvqg")) {
                        fail("writing the GE bits ('" + name + "') needs the ARMv7E-M DSP extension");
                    }
                    operandFail(0, ops[0], "an M-profile special register (apsr_nzcvq, msp, psp, primask, basepri, basepri_max, faultmask, control, ...)");
                }
                uint32_t rn = reg(ops, 1);
                noSpPc(rn, 1);
                emitW(0xF380 | rn, 0x8800 | static_cast<uint32_t>(sys));
                return;
            }
            case Kind::Cdp: {
                count(ops, 6, 6, "coproc, opc1, crd, crn, crm, opc2");
                uint32_t cp = coproc(ops, 0), opc1 = immRange(ops, 1, 0, 15);
                uint32_t crd = creg(ops, 2), crn = creg(ops, 3), crm = creg(ops, 4), opc2 = immRange(ops, 5, 0, 7);
                emitW(spec.a | (opc1 << 4) | crn, (crd << 12) | (cp << 8) | (opc2 << 5) | crm);
                return;
            }
            case Kind::McrMrc: {
                count(ops, 5, 6, "coproc, opc1, rt, crn, crm{, opc2}");
                bool isRead = (spec.a & 0x10) != 0;
                uint32_t cp = coproc(ops, 0), opc1 = immRange(ops, 1, 0, 7);
                uint32_t rt;
                if (isRead && plainWord(ops[2]) == "apsr_nzcv") {
                    rt = 15;
                } else {
                    rt = reg(ops, 2);
                    noSpPc(rt, 2);
                }
                uint32_t crn = creg(ops, 3), crm = creg(ops, 4);
                uint32_t opc2 = ops.size() == 6 ? immRange(ops, 5, 0, 7) : 0;
                emitW(spec.a | (opc1 << 5) | crn, (rt << 12) | (cp << 8) | (opc2 << 5) | 0x10 | crm);
                return;
            }
            case Kind::McrrMrrc: {
                count(ops, 5, 5, "coproc, opc1, rt, rt2, crm");
                uint32_t cp = coproc(ops, 0), opc1 = immRange(ops, 1, 0, 15);
                uint32_t rt = reg(ops, 2), rt2 = reg(ops, 3), crm = creg(ops, 4);
                noSpPc(rt, 2);
                noSpPc(rt2, 3);
                if ((spec.a & 0x10) && rt == rt2) fail("'" + mn_ + "' needs two different destination registers");
                emitW(spec.a | rt2, (rt << 12) | (cp << 8) | (opc1 << 4) | crm);
                return;
            }
            case Kind::LdcStc:
                encodeLdcStc(spec.a, ops);
                return;
        }
    }

    // --- data processing ---------------------------------------------------
    void encodeLogical(const Spec &spec, const std::vector<Operand> &ops) {
        uint32_t rd = 0, rn = 0;
        size_t src = 0;
        dpOperands(ops, rd, rn, src, "rd, rn, operand2' or 'rd, operand2");
        uint32_t op = spec.a;
        if (plainReg(ops[src]) >= 0) {
            uint32_t rm = reg(ops, src);
            Shift sh = optShift(ops, src + 1);
            bool commutative = op == 0x0 || op == 0x2 || op == 0x4 || op == 0xA;
            bool shape = rd == rn || (commutative && rd == rm);
            if (narrow(spec.b != kNone && noShift(sh) && isLow(rd) && isLow(rn) && isLow(rm) && shape && flagsMatch())) {
                emit16(0x4000 | (spec.b << 6) | ((rd == rn ? rm : rn) << 3) | rd);
                return;
            }
            noSpPc(rd, 0);
            noSpPc(rn, src - 1);
            noSpPc(rm, src);
            emitW(0xEA00 | (op << 5) | (s_ ? 0x10u : 0) | rn, shiftBits(sh) | (rd << 8) | rm);
            return;
        }
        uint32_t v = imm(ops, src), enc = 0;
        if (!thumbModImm(v, enc)) {
            // and/bic, orr/orn and adc/sbc each take the other's complemented immediate.
            static const std::unordered_map<uint32_t, uint32_t> partner = {
                {0x0, 0x1}, {0x1, 0x0}, {0x2, 0x3}, {0x3, 0x2}, {0xA, 0xB}, {0xB, 0xA}};
            auto it = partner.find(op);
            if (it != partner.end() && thumbModImm(~v, enc)) {
                op = it->second;
            } else {
                rangeFail("immediate " + hexStr(v) + " can't be encoded as a Thumb-2 modified immediate");
            }
        }
        noSpPc(rd, 0);
        noSpPc(rn, src - 1);
        emitW(0xF000 | imm12Hw1(enc) | (op << 5) | (s_ ? 0x10u : 0) | rn, imm12Hw2(enc) | (rd << 8));
    }

    // One add/sub immediate attempt; returns false (emitting nothing) if no encoding fits.
    bool tryAddSubImm(bool isSub, uint32_t rd, uint32_t rn, uint32_t v, bool twoOp, bool wide, bool doEmit) {
        bool canWide = q_ != 'n' && wide;
        bool canNarrow = q_ != 'w' && !wide;
        if (rn == 13) {
            if (canNarrow && !s_ && !isSub && isLow(rd) && v <= 1020 && (v & 3) == 0) {
                if (doEmit) emit16(0xA800 | (rd << 8) | (v >> 2));
                return true;
            }
            if (canNarrow && !s_ && rd == 13 && v <= 508 && (v & 3) == 0) {
                if (doEmit) emit16((isSub ? 0xB080u : 0xB000u) | (v >> 2));
                return true;
            }
        } else if (rn == 15) {
            // pc-relative add/sub is ADR's 32-bit T2/T3 (the 16-bit form is spelled `adr`).
            if (s_) return false;
            if (canWide && v <= 4095) {
                if (doEmit) {
                    noSpPc(rd, 0);
                    emitW((isSub ? 0xF2AFu : 0xF20Fu) | imm12Hw1(v), imm12Hw2(v) | (rd << 8));
                }
                return true;
            }
            return false;
        } else if (canNarrow && flagsMatch() && isLow(rd) && isLow(rn)) {
            // The two-operand spelling takes T2 (imm8); three operands prefer T1 (imm3).
            if (!twoOp && v <= 7) {
                if (doEmit) emit16((isSub ? 0x1E00u : 0x1C00u) | (v << 6) | (rn << 3) | rd);
                return true;
            }
            if (rd == rn && v <= 255) {
                if (doEmit) emit16((isSub ? 0x3800u : 0x3000u) | (rd << 8) | v);
                return true;
            }
        }
        if (!canWide) return false;
        uint32_t enc = 0;
        if (thumbModImm(v, enc)) {
            if (doEmit) {
                if (rn == 13) {
                    noPc(rd, 0);
                } else {
                    noSpPc(rd, 0);
                }
                emitW((isSub ? 0xF1A0u : 0xF100u) | imm12Hw1(enc) | (s_ ? 0x10u : 0) | rn, imm12Hw2(enc) | (rd << 8));
            }
            return true;
        }
        if (!s_ && v <= 4095) {
            if (doEmit) {
                if (rn == 13) {
                    noPc(rd, 0);
                } else {
                    noSpPc(rd, 0);
                }
                emitW((isSub ? 0xF2A0u : 0xF200u) | imm12Hw1(v) | rn, imm12Hw2(v) | (rd << 8));
            }
            return true;
        }
        return false;
    }

    void encodeAddSub(bool isSub, const std::vector<Operand> &ops) {
        uint32_t rd = 0, rn = 0;
        size_t src = 0;
        dpOperands(ops, rd, rn, src, "rd, rn, operand2' or 'rd, operand2");
        if (plainReg(ops[src]) >= 0) {
            uint32_t rm = reg(ops, src);
            Shift sh = optShift(ops, src + 1);
            uint32_t other = rd == rn ? rm : rn;
            bool t1 = noShift(sh) && isLow(rd) && isLow(rn) && isLow(rm) && flagsMatch();
            bool t2 = !isSub && !s_ && noShift(sh) && (rd == rn || rd == rm) && !(rd == 15 && other == 15);
            // The two-operand spelling prefers the high-register form T2; three operands prefer T1.
            bool twoOp = src == 1;
            if (q_ != 'w') {
                if (t1 && !(twoOp && t2)) {
                    emit16((isSub ? 0x1A00u : 0x1800u) | (rm << 6) | (rn << 3) | rd);
                    return;
                }
                if (t2) {
                    emit16(0x4400 | ((rd >> 3) << 7) | (other << 3) | (rd & 7));
                    return;
                }
            }
            if (rn == 13) {
                noPc(rd, 0);
                noSpPc(rm, src);
                if (rd == 13 && (sh.type != 0 || sh.amount > 3)) fail("'" + mn_ + "' sp destination only allows 'lsl 0..3'");
            } else {
                noSpPc(rd, 0);
                noPc(rn, src - 1);
                noSpPc(rm, src);
            }
            emitW(0xEB00 | ((isSub ? 0xDu : 0x8u) << 5) | (s_ ? 0x10u : 0) | rn, shiftBits(sh) | (rd << 8) | rm);
            return;
        }
        uint32_t v = imm(ops, src);
        bool twoOp = src == 1;
        // 16-bit before 32-bit; a negative immediate becomes the opposite operation.
        for (bool wide : {false, true}) {
            if (tryAddSubImm(isSub, rd, rn, v, twoOp, wide, false)) {
                tryAddSubImm(isSub, rd, rn, v, twoOp, wide, true);
                return;
            }
            if (v != 0 && tryAddSubImm(!isSub, rd, rn, 0u - v, twoOp, wide, false)) {
                tryAddSubImm(!isSub, rd, rn, 0u - v, twoOp, wide, true);
                return;
            }
        }
        if (q_ == 'n') fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        rangeFail("immediate " + hexStr(v) + " can't be encoded for '" + mn_ + "'");
        emitW(0, 0);
    }

    void encodeRsb(const std::vector<Operand> &ops) {
        uint32_t rd = 0, rn = 0;
        size_t src = 0;
        dpOperands(ops, rd, rn, src, "rd, rn, operand2' or 'rd, operand2");
        if (plainReg(ops[src]) >= 0) {
            uint32_t rm = reg(ops, src);
            Shift sh = optShift(ops, src + 1);
            noSpPc(rd, 0);
            noSpPc(rn, src - 1);
            noSpPc(rm, src);
            emitW(0xEBC0 | (s_ ? 0x10u : 0) | rn, shiftBits(sh) | (rd << 8) | rm);
            return;
        }
        uint32_t v = imm(ops, src), enc = 0;
        if (narrow(v == 0 && isLow(rd) && isLow(rn) && flagsMatch())) {
            emit16(0x4240 | (rn << 3) | rd);
            return;
        }
        if (!thumbModImm(v, enc)) rangeFail("immediate " + hexStr(v) + " can't be encoded as a Thumb-2 modified immediate");
        noSpPc(rd, 0);
        noSpPc(rn, src - 1);
        emitW(0xF1C0 | imm12Hw1(enc) | (s_ ? 0x10u : 0) | rn, imm12Hw2(enc) | (rd << 8));
    }

    void encodeMov(const std::vector<Operand> &ops) {
        count(ops, 2, 3, "rd, operand2");
        uint32_t rd = reg(ops, 0);
        if (plainReg(ops[1]) >= 0) {
            uint32_t rm = reg(ops, 1);
            Shift sh = optShift(ops, 2);
            if (!noShift(sh)) {
                encodeShiftImm(sh, rd, rm);
                return;
            }
            if (s_) {
                if (narrow(isLow(rd) && isLow(rm) && !inIT_)) {
                    emit16((rm << 3) | rd);
                    return;
                }
                noSpPc(rd, 0);
                noSpPc(rm, 1);
                emitW(0xEA5F, (rd << 8) | rm);
                return;
            }
            if (narrow(true)) {
                emit16(0x4600 | ((rd >> 3) << 7) | (rm << 3) | (rd & 7));
                return;
            }
            if (rd == 15 || rm == 15 || (rd == 13 && rm == 13)) fail("'" + mn_ + "' can't use pc, or sp for both operands");
            emitW(0xEA4F, (rd << 8) | rm);
            return;
        }
        if (ops.size() == 3) fail("'" + mn_ + "': an immediate operand can't be shifted");
        uint32_t v = imm(ops, 1), enc = 0;
        if (narrow(isLow(rd) && v <= 255 && flagsMatch())) {
            emit16(0x2000 | (rd << 8) | v);
            return;
        }
        noSpPc(rd, 0);
        if (!s_ && q_ != 'w' && v > 255 && v <= 0xFFFF) {
            emitW(0xF240 | imm12Hw1(v & 0xFFF) | (v >> 12), imm12Hw2(v & 0xFFF) | (rd << 8));
            return;
        }
        if (thumbModImm(v, enc)) {
            emitW(0xF04F | imm12Hw1(enc) | (s_ ? 0x10u : 0), imm12Hw2(enc) | (rd << 8));
            return;
        }
        if (thumbModImm(~v, enc)) {
            emitW(0xF06F | imm12Hw1(enc) | (s_ ? 0x10u : 0), imm12Hw2(enc) | (rd << 8));
            return;
        }
        if (!s_ && v <= 0xFFFF) {
            emitW(0xF240 | imm12Hw1(v & 0xFFF) | (v >> 12), imm12Hw2(v & 0xFFF) | (rd << 8));
            return;
        }
        rangeFail("immediate " + hexStr(v) + " can't be encoded as a Thumb-2 modified immediate or 16-bit value");
        emitW(0, 0);
    }

    void encodeMvn(const std::vector<Operand> &ops) {
        count(ops, 2, 3, "rd, operand2");
        uint32_t rd = reg(ops, 0);
        if (plainReg(ops[1]) >= 0) {
            uint32_t rm = reg(ops, 1);
            Shift sh = optShift(ops, 2);
            if (narrow(noShift(sh) && isLow(rd) && isLow(rm) && flagsMatch())) {
                emit16(0x43C0 | (rm << 3) | rd);
                return;
            }
            noSpPc(rd, 0);
            noSpPc(rm, 1);
            emitW(0xEA6F | (s_ ? 0x10u : 0), shiftBits(sh) | (rd << 8) | rm);
            return;
        }
        if (ops.size() == 3) fail("'" + mn_ + "': an immediate operand can't be shifted");
        uint32_t v = imm(ops, 1), enc = 0;
        noSpPc(rd, 0);
        uint32_t base = 0xF06F;
        if (!thumbModImm(v, enc)) {
            if (thumbModImm(~v, enc)) {
                base = 0xF04F;
            } else {
                rangeFail("immediate " + hexStr(v) + " can't be encoded as a Thumb-2 modified immediate");
            }
        }
        emitW(base | imm12Hw1(enc) | (s_ ? 0x10u : 0), imm12Hw2(enc) | (rd << 8));
    }

    void encodeTest(const std::string &base, const Spec &spec, const std::vector<Operand> &ops) {
        count(ops, 2, 3, "rn, operand2");
        uint32_t rn = reg(ops, 0);
        uint32_t op = spec.a;
        bool cmpLike = base == "cmp" || base == "cmn";
        if (plainReg(ops[1]) >= 0) {
            uint32_t rm = reg(ops, 1);
            Shift sh = optShift(ops, 2);
            if (q_ != 'w' && spec.b != kNone && noShift(sh) && isLow(rn) && isLow(rm)) {
                emit16(0x4000 | (spec.b << 6) | (rm << 3) | rn);
                return;
            }
            if (q_ != 'w' && base == "cmp" && noShift(sh) && !(isLow(rn) && isLow(rm)) && rn != 15 && rm != 15) {
                emit16(0x4500 | ((rn >> 3) << 7) | (rm << 3) | (rn & 7));
                return;
            }
            if (cmpLike) {
                noPc(rn, 0);
            } else {
                noSpPc(rn, 0);
            }
            noSpPc(rm, 1);
            emitW(0xEA10 | (op << 5) | rn, shiftBits(sh) | 0x0F00 | rm);
            return;
        }
        if (ops.size() == 3) fail("'" + mn_ + "': an immediate operand can't be shifted");
        uint32_t v = imm(ops, 1), enc = 0;
        if (narrow(base == "cmp" && isLow(rn) && v <= 255)) {
            emit16(0x2800 | (rn << 8) | v);
            return;
        }
        if (!thumbModImm(v, enc)) {
            if (cmpLike && thumbModImm(0u - v, enc)) {
                op = op == 0xD ? 0x8 : 0xD;
            } else {
                rangeFail("immediate " + hexStr(v) + " can't be encoded as a Thumb-2 modified immediate");
            }
        }
        if (cmpLike) {
            noPc(rn, 0);
        } else {
            noSpPc(rn, 0);
        }
        emitW(0xF010 | imm12Hw1(enc) | (op << 5) | rn, imm12Hw2(enc) | 0x0F00);
    }

    // lsl/lsr/asr/ror by an immediate: 16-bit (not ror) or MOV with a shifted register.
    void encodeShiftImm(const Shift &sh, uint32_t rd, uint32_t rm) {
        if (narrow(sh.type != 3 && isLow(rd) && isLow(rm) && flagsMatch())) {
            emit16((sh.type << 11) | ((sh.amount & 0x1F) << 6) | (rm << 3) | rd);
            return;
        }
        noSpPc(rd, 0);
        noSpPc(rm, 1);
        emitW(0xEA4F | (s_ ? 0x10u : 0), shiftBits(sh) | (rd << 8) | rm);
    }

    void encodeShift(const Spec &spec, const std::vector<Operand> &ops) {
        count(ops, 2, 3, "rd, rm, amount|rs");
        uint32_t rd = reg(ops, 0), rn = ops.size() == 3 ? reg(ops, 1) : rd;
        const Operand &third = ops.back();
        if (plainReg(third) >= 0) {
            uint32_t rm = reg(ops, ops.size() - 1);
            if (narrow(rd == rn && isLow(rd) && isLow(rm) && flagsMatch())) {
                emit16(0x4000 | (spec.b << 6) | (rm << 3) | rd);
                return;
            }
            noSpPc(rd, 0);
            noSpPc(rn, 1);
            noSpPc(rm, ops.size() - 1);
            emitW(0xFA00 | (spec.a << 5) | (s_ ? 0x10u : 0) | rn, 0xF000 | (rd << 8) | rm);
            return;
        }
        if (third.bracketed || isShiftOperand(third)) operandFail(ops.size() - 1, third, "a shift amount or register");
        std::vector<Syllable> syls{{0, SylKind::Symbol, std::string(spec.a == 0 ? "lsl" : spec.a == 1 ? "lsr" : spec.a == 2 ? "asr" : "ror"), {}}};
        syls.insert(syls.end(), third.expr.begin(), third.expr.end());
        Shift sh = parseShift(syls, 0);
        if (sh.type == 0 && sh.amount == 0) {
            if (s_) {
                std::vector<Operand> movOps{ops[0], ops[ops.size() == 3 ? 1 : 0]};
                encodeMov(movOps);
                return;
            }
            // LSL #0 without S is MOV.W (MOV register T3).
            if (rd == 15 || rn == 15 || (rd == 13 && rn == 13)) fail("'" + mn_ + "' can't use pc, or sp for both operands");
            emitW(0xEA4F, (rd << 8) | rn);
            return;
        }
        encodeShiftImm(sh, rd, rn);
    }

    void encodeMul(const std::vector<Operand> &ops) {
        count(ops, 2, 3, "rd, rn, rm");
        // The two-operand `mul rd, rm` multiplies into rd: Rn = rm, Rm = rd.
        uint32_t rd = reg(ops, 0), rn = reg(ops, 1), rm = ops.size() == 3 ? reg(ops, 2) : rd;
        bool shape = rd == rm || rd == rn;
        if (narrow(isLow(rd) && isLow(rn) && isLow(rm) && shape && flagsMatch())) {
            emit16(0x4340 | ((rd == rm ? rn : rm) << 3) | rd);
            return;
        }
        if (s_) {
            fail("'" + mn_ + "' only has a 16-bit encoding: low registers, rd equal to rn or rm, outside an IT block");
        }
        noSpPc(rd, 0);
        noSpPc(rn, 1);
        noSpPc(rm, ops.size() - 1);
        emitW(0xFB00 | rn, 0xF000 | (rd << 8) | rm);
    }

    void encodeAdr(const std::vector<Operand> &ops) {
        count(ops, 2, 2, "rd, label");
        uint32_t rd = reg(ops, 0);
        if (ops[1].bracketed || plainReg(ops[1]) >= 0) operandFail(1, ops[1], "a label");
        Address a;
        a.literal = true;
        a.target = ops[1].expr;
        bool resolved = false;
        int64_t off = literalOffset(a, resolved);
        bool fits = isLow(rd) && off >= 0 && off <= 1020 && (off & 3) == 0;
        if (q_ == 'n' && !isLow(rd)) fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        if (isLow(rd) && chooseNarrow(fits, resolved)) {
            if (!fits) rangeFail("'adr' target '" + sylText(ops[1].expr) + "' is out of 16-bit range (0..1020, word-aligned)");
            emit16(0xA000 | (rd << 8) | ((static_cast<uint32_t>(off) >> 2) & 0xFF));
            return;
        }
        noSpPc(rd, 0);
        if (off < -4095 || off > 4095) {
            rangeFail("'adr' target '" + sylText(ops[1].expr) + "' is out of range -4095..4095");
            off = 0;
        }
        uint32_t mag = static_cast<uint32_t>(off < 0 ? -off : off);
        emitW((off < 0 ? 0xF2AFu : 0xF20Fu) | imm12Hw1(mag), imm12Hw2(mag) | (rd << 8));
    }

    void encodeMovWT(bool top, const std::vector<Operand> &ops) {
        uint32_t rd = reg(ops, 0);
        noSpPc(rd, 0);
        const Operand &op = ops[1];
        if (!isImmOperand(op)) operandFail(1, op, "a 16-bit immediate or a label");
        bool symbolic = false;
        std::function<void(const std::vector<Syllable> &)> scan = [&](const std::vector<Syllable> &syls) {
            for (const auto &s : syls) {
                if (s.kind == SylKind::Symbol && !equates_.count(s.text)) symbolic = true;
                if (s.kind == SylKind::Group) scan(s.group);
            }
        };
        scan(op.expr);
        std::string externalName;
        bool needsBaseShift = false, needsDataShift = false;
        uint32_t full = evalExpr(op.expr, &externalName, &needsBaseShift, &needsDataShift);
        uint32_t imm16;
        if (symbolic) {
            imm16 = top ? (full >> 16) & 0xFFFFu : full & 0xFFFFu;
            if (stage_ == 2 && allowExternal_) {
                uint16_t kind = top ? dialect_.relocMovTHi : dialect_.relocMovWLo;
                if (needsBaseShift) relocations_.push_back({offset_, "..", kind});
                if (needsDataShift) relocations_.push_back({offset_, "..d", kind});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName, kind});
            }
        } else {
            if (full > 0xFFFF) rangeFail("'" + mn_ + "' immediate " + hexStr(full) + " is out of range 0..0xffff");
            imm16 = full & 0xFFFF;
        }
        emitW((top ? 0xF2C0u : 0xF240u) | imm12Hw1(imm16 & 0xFFF) | (imm16 >> 12), imm12Hw2(imm16 & 0xFFF) | (rd << 8));
    }

    // --- loads and stores ---------------------------------------------------
    void encodeLdSt(const LdStDesc &desc, const std::vector<Operand> &ops) {
        if (ops.size() < 2) fail("'" + mn_ + "' takes 'rt, address'");
        uint32_t rt = reg(ops, 0);
        Address a = parseAddress(ops, 1, true, true);
        uint32_t wide8 = desc.wide12 & ~0x80u;
        bool narrowSize = desc.size != 4;
        if (desc.load && narrowSize && rt == 15) {
            fail("'" + mn_ + "' can't load pc (that encoding space is PLD/PLI and the memory hints)");
        }
        if (narrowSize || !desc.load) {
            if (desc.load ? rt == 13 : (narrowSize ? badReg(rt) : rt == 15)) {
                fail("'" + mn_ + "' operand 1 can't be " + std::string(rt == 13 ? "sp" : "pc"));
            }
        }
        if (a.literal || (a.rn == 15 && !a.regOffset)) {
            if (!desc.load) fail("'" + mn_ + "' has no PC-relative form");
            if (a.wb) fail("'" + mn_ + "' can't write back to pc");
            bool resolved = false;
            int64_t off = literalOffset(a, resolved);
            bool fits = desc.size == 4 && !desc.sign && isLow(rt) && off >= 0 && off <= 1020 && (off & 3) == 0;
            bool canNarrow = desc.size == 4 && isLow(rt);
            bool useNarrow = a.literal ? (canNarrow && chooseNarrow(fits, resolved)) : narrow(fits);
            if (useNarrow) {
                if (!fits) rangeFail("'" + mn_ + "' literal offset " + std::to_string(off) + " is out of 16-bit range (0..1020, word-aligned)");
                emit16(0x4800 | (rt << 8) | ((static_cast<uint32_t>(off) >> 2) & 0xFF));
                return;
            }
            if (off < -4095 || off > 4095) {
                rangeFail("'" + mn_ + "' literal offset " + std::to_string(off) + " is out of range -4095..4095");
                off = 0;
            }
            uint32_t mag = static_cast<uint32_t>(off < 0 ? -off : off);
            emitW(wide8 | 0xF | (off >= 0 ? 0x80u : 0), (rt << 12) | mag);
            return;
        }
        if (a.rn == 15) fail("'" + mn_ + "' can't use pc as the base of a register offset");
        if (a.regOffset) {
            if (narrow(isLow(rt) && isLow(a.rn) && isLow(a.rm) && !a.explicitShift)) {
                emit16(desc.narrowReg | (a.rm << 6) | (a.rn << 3) | rt);
                return;
            }
            noSpPc(a.rm, 1);
            emitW(wide8 | a.rn, (rt << 12) | (a.lsl << 4) | a.rm);
            return;
        }
        int32_t off = a.offset;
        if (a.wb) {
            if (a.rn == rt) fail("'" + mn_ + "' can't write back to its own transfer register");
            if (off < -255 || off > 255) {
                rangeFail("offset " + std::to_string(off) + " is out of range -255..255");
                off = 0;
            }
            uint32_t mag = static_cast<uint32_t>(off < 0 ? -off : off);
            uint32_t puw = 0x800 | (a.pre ? 0x400u : 0) | (off >= 0 ? 0x200u : 0) | 0x100;
            emitW(wide8 | a.rn, (rt << 12) | puw | mag);
            return;
        }
        uint32_t sz = desc.size;
        bool immFits = desc.narrowImm != kNone && isLow(rt) && isLow(a.rn) && off >= 0 && off % static_cast<int32_t>(sz) == 0 &&
                       off / static_cast<int32_t>(sz) <= 31;
        if (q_ != 'w' && immFits) {
            emit16(desc.narrowImm | ((static_cast<uint32_t>(off) / sz) << 6) | (a.rn << 3) | rt);
            return;
        }
        bool spFits = sz == 4 && a.rn == 13 && isLow(rt) && off >= 0 && off <= 1020 && (off & 3) == 0;
        if (q_ != 'w' && spFits) {
            emit16((desc.load ? 0x9800u : 0x9000u) | (rt << 8) | (static_cast<uint32_t>(off) >> 2));
            return;
        }
        if (off >= 0 && off <= 4095) {
            emitW(desc.wide12 | a.rn, (rt << 12) | static_cast<uint32_t>(off));
            return;
        }
        if (off < 0 && off >= -255) {
            emitW(wide8 | a.rn, (rt << 12) | 0xC00 | static_cast<uint32_t>(-off));
            return;
        }
        rangeFail("offset " + std::to_string(off) + " is out of range -255..4095");
        emitW(0, 0);
    }

    void encodePreload(uint32_t base12, const std::vector<Operand> &ops) {
        count(ops, 1, 1, "address");
        Address a = parseAddress(ops, 0, true, false);
        uint32_t base8 = base12 & ~0x80u;
        if (a.wb) fail("'" + mn_ + "' has no writeback form");
        if (a.literal || (a.rn == 15 && !a.regOffset)) {
            bool resolved = false;
            int64_t off = literalOffset(a, resolved);
            if (off < -4095 || off > 4095) {
                rangeFail("'" + mn_ + "' literal offset " + std::to_string(off) + " is out of range -4095..4095");
                off = 0;
            }
            uint32_t mag = static_cast<uint32_t>(off < 0 ? -off : off);
            emitW(base8 | 0xF | (off >= 0 ? 0x80u : 0), 0xF000 | mag);
            return;
        }
        if (a.rn == 15) fail("'" + mn_ + "' can't use pc as the base of a register offset");
        if (a.regOffset) {
            noSpPc(a.rm, 0);
            emitW(base8 | a.rn, 0xF000 | (a.lsl << 4) | a.rm);
            return;
        }
        if (a.offset >= 0 && a.offset <= 4095) {
            emitW(base12 | a.rn, 0xF000 | static_cast<uint32_t>(a.offset));
            return;
        }
        if (a.offset < 0 && a.offset >= -255) {
            emitW(base8 | a.rn, 0xFC00 | static_cast<uint32_t>(-a.offset));
            return;
        }
        rangeFail("offset " + std::to_string(a.offset) + " is out of range -255..4095");
        emitW(0, 0);
    }

    void encodeDual(bool load, const std::vector<Operand> &ops) {
        if (ops.size() < 3) fail("'" + mn_ + "' takes 'rt, rt2, address'");
        uint32_t rt = reg(ops, 0), rt2 = reg(ops, 1);
        noSpPc(rt, 0);
        noSpPc(rt2, 1);
        if (load && rt == rt2) fail("'" + mn_ + "' needs two different registers");
        Address a = parseAddress(ops, 2, false, true);
        int64_t off = a.offset;
        bool pre = a.pre, wb = a.wb;
        uint32_t rn = a.rn;
        if (a.literal || (rn == 15)) {
            if (!load) fail("'strd' has no PC-relative form");
            if (wb) fail("'" + mn_ + "' can't write back to pc");
            bool resolved = false;
            off = literalOffset(a, resolved);
            rn = 15;
        } else if (wb && (rn == rt || rn == rt2)) {
            fail("'" + mn_ + "' can't write back to one of its transfer registers");
        }
        if (off < -1020 || off > 1020 || (off & 3)) {
            rangeFail("'" + mn_ + "' offset " + std::to_string(off) + " must be a multiple of 4 in -1020..1020");
            off = 0;
        }
        uint32_t mag = static_cast<uint32_t>(off < 0 ? -off : off) >> 2;
        uint32_t hw1 = 0xE840 | (pre ? 0x100u : 0) | (off >= 0 ? 0x80u : 0) | (wb ? 0x20u : 0) | (load ? 0x10u : 0) | rn;
        emitW(hw1, (rt << 12) | (rt2 << 8) | mag);
    }

    // --- block transfers -----------------------------------------------------
    void encodeBlock(bool load, bool db, const std::vector<Operand> &ops) {
        if (ops.empty()) fail("'" + mn_ + "' takes '{wb} rn, registers...'");
        bool wb = false;
        uint32_t rn = baseWithWriteback(ops, 0, wb);
        uint32_t list = regList(ops, 1);
        bool inList = (list >> rn) & 1;
        if (!db && (list & ~0xFFu) == 0 && isLow(rn)) {
            bool ok = load ? (wb != inList) : (wb && (!inList || (list & ((1u << rn) - 1)) == 0));
            if (narrow(ok)) {
                emit16((load ? 0xC800u : 0xC000u) | (rn << 8) | list);
                return;
            }
        } else if (q_ == 'n') {
            fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        }
        if (load && wb && inList) fail("'" + mn_ + "' can't write back to a base register that is also in its list");
        checkWideList(load, list);
        if (rn == 15) fail("'" + mn_ + "' base register can't be pc");
        if (!load && wb && inList) fail("'" + mn_ + "' can't write back to a base register that is also in its list");
        uint32_t hw1 = (db ? 0xE900u : 0xE880u) | (wb ? 0x20u : 0) | (load ? 0x10u : 0) | rn;
        emitW(hw1, list);
    }

    void checkWideList(bool load, uint32_t list) {
        if (popCount(list) < 2) fail("'" + mn_ + "' needs at least two registers in its 32-bit encoding");
        if (list & (1u << 13)) fail("'" + mn_ + "' register list can't include sp");
        if (!load && (list & (1u << 15))) fail("'" + mn_ + "' register list can't include pc");
        if (load && (list & (1u << 15)) && (list & (1u << 14))) fail("'" + mn_ + "' register list can't include both lr and pc");
    }

    void encodePushPop(bool push, const std::vector<Operand> &ops) {
        uint32_t list = regList(ops, 0);
        uint32_t extra = push ? (1u << 14) : (1u << 15);
        if (narrow((list & ~(0xFFu | extra)) == 0)) {
            emit16((push ? 0xB400u : 0xBC00u) | ((list & extra) ? 0x100u : 0) | (list & 0xFF));
            return;
        }
        if (popCount(list) == 1) {
            uint32_t rt = 0;
            while (!(list & (1u << rt))) rt++;
            if (rt == 13 || (push && rt == 15)) fail("'" + mn_ + "' register list can't include " + std::string(rt == 13 ? "sp" : "pc"));
            emitW(push ? 0xF84Du : 0xF85Du, (rt << 12) | (push ? 0xD04u : 0xB04u));
            return;
        }
        checkWideList(!push, list);
        emitW(push ? 0xE92Du : 0xE8BDu, list);
    }

    // --- branches ------------------------------------------------------------
    // B T1/T3 (conditional) and T2/T4; `cond` is -1 for an unconditional branch.
    void encodeBranch(int cond, const Operand &target) {
        if (target.bracketed || plainReg(target) >= 0 || isShiftOperand(target)) operandFail(0, target, "a label");
        if (cond < 0) {
            bool resolved = false;
            std::string ext;
            uint32_t addr = evalTarget(target.expr, resolved, &ext);
            int64_t off = static_cast<int64_t>(static_cast<int32_t>(addr - (here() + 4)));
            bool fits = resolved && off >= -2048 && off <= 2046;
            if (chooseNarrow(fits, resolved)) {
                if (stage_ == 2 && !ext.empty()) fail("'" + mn_ + "' can't reach external symbol '" + ext + "' in 16 bits");
                if (!fits) rangeFail("branch target '" + sylText(target.expr) + "' is out of 16-bit range (-2048..2046)");
                emit16(0xE000 | ((static_cast<uint32_t>(off) >> 1) & 0x7FF));
                return;
            }
            encodeWideBranch(0x9000, target, true);
            return;
        }
        bool resolved = false;
        std::string ext;
        uint32_t addr = evalTarget(target.expr, resolved, &ext);
        if (stage_ == 2 && !ext.empty()) fail("conditional branch to external symbol '" + ext + "' isn't supported");
        int64_t off = static_cast<int64_t>(static_cast<int32_t>(addr - (here() + 4)));
        bool fits = off >= -256 && off <= 254;
        if (chooseNarrow(fits, resolved)) {
            if (!fits) rangeFail("branch target '" + sylText(target.expr) + "' is out of 16-bit range (-256..254)");
            emit16(0xD000 | (static_cast<uint32_t>(cond) << 8) | ((static_cast<uint32_t>(off) >> 1) & 0xFF));
            return;
        }
        if (off & 1) rangeFail("branch target '" + sylText(target.expr) + "' isn't halfword-aligned");
        if (off < -1048576 || off > 1048574) {
            rangeFail("branch target '" + sylText(target.expr) + "' is out of range (-1048576..1048574)");
            off = 0;
        }
        uint32_t u = static_cast<uint32_t>(off);
        uint32_t s = (u >> 20) & 1, j2 = (u >> 19) & 1, j1 = (u >> 18) & 1, imm6 = (u >> 12) & 0x3F, imm11 = (u >> 1) & 0x7FF;
        emitW(0xF000 | (s << 10) | (static_cast<uint32_t>(cond) << 6) | imm6, 0x8000 | (j1 << 13) | (j2 << 11) | imm11);
    }

    // BL/B.W (T1/T4): imm32 = S:I1:I2:imm10:imm11:0, I1 = NOT(J1 XOR S), I2 = NOT(J2 XOR S). A
    // target in this object needs no relocation; an external one gets a Branch relocation.
    void encodeWideBranch(uint32_t hw2Base, const Operand &target, bool alreadyChecked) {
        if (!alreadyChecked && (target.bracketed || plainReg(target) >= 0 || isShiftOperand(target))) {
            operandFail(0, target, "a label");
        }
        if (q_ == 'n') fail("'" + mn_ + "' has no 16-bit encoding for these operands");
        std::string externalName;
        if (refersToRam(target.expr)) fail("'" + sylText(target.expr) + "' is a RAM address, not code in flash");
        uint32_t targetAddr = evalExpr(target.expr, &externalName);
        if (stage_ == 2 && allowExternal_ && !externalName.empty()) {
            relocations_.push_back({offset_, externalName, dialect_.relocBranch});
            emit16(0xF000);
            emit16(hw2Base);
            return;
        }
        int64_t off = static_cast<int64_t>(static_cast<int32_t>(targetAddr - (here() + 4)));
        if (off & 1) rangeFail("branch target '" + sylText(target.expr) + "' isn't halfword-aligned");
        if (off < -16777216 || off > 16777214) {
            rangeFail("branch target '" + sylText(target.expr) + "' is out of range (+-16MB)");
            off = 0;
        }
        uint32_t u = static_cast<uint32_t>(off);
        uint32_t s = (u >> 24) & 1, i1 = (u >> 23) & 1, i2 = (u >> 22) & 1;
        uint32_t imm10 = (u >> 12) & 0x3FF, imm11 = (u >> 1) & 0x7FF;
        uint32_t j1 = (i1 ^ s) ^ 1, j2 = (i2 ^ s) ^ 1;
        emit16(0xF000 | (s << 10) | imm10);
        emit16(hw2Base | (j1 << 13) | (j2 << 11) | imm11);
    }

    void encodeIt(const std::string &pattern, const std::vector<Operand> &ops) {
        count(ops, 1, 1, "condition");
        if (q_ == 'w') fail("'" + mn_ + "' has no 32-bit encoding");
        int fc = condCode(plainWord(ops[0]));
        if (fc < 0) operandFail(0, ops[0], "a condition (eq, ne, hs, lo, mi, pl, vs, vc, hi, ls, ge, lt, gt, le, al)");
        if (fc == 14 && pattern.find('e') != std::string::npos) fail("an 'al' IT block can't have an else slot");
        uint32_t mask = 0;
        uint32_t fc0 = static_cast<uint32_t>(fc) & 1;
        for (size_t i = 0; i < pattern.size(); i++) {
            uint32_t bit = pattern[i] == 't' ? fc0 : fc0 ^ 1;
            mask |= bit << (3 - i);
        }
        mask |= 1u << (3 - pattern.size());
        itConds_.push_back(fc);
        for (char ch : pattern) itConds_.push_back(ch == 't' ? fc : (fc ^ 1));
        emit16(0xBF00 | (static_cast<uint32_t>(fc) << 4) | mask);
    }

    uint32_t barrierOption(const Operand &op, const std::string &base) {
        static const std::unordered_map<std::string, uint32_t> names = {
            {"sy", 0xF},  {"st", 0xE},    {"ish", 0xB}, {"ishst", 0xA}, {"nsh", 0x7},
            {"nshst", 0x6}, {"un", 0x7}, {"unst", 0x6}, {"osh", 0x3},   {"oshst", 0x2},
        };
        std::string w = plainWord(op);
        if (!w.empty()) {
            auto it = names.find(w);
            if (it == names.end() || (base == "isb" && it->second != 0xF)) fail("'" + w + "' isn't a valid '" + base + "' option");
            return it->second;
        }
        if (op.bracketed) fail("'" + base + "' option must be a name or 0..15");
        uint32_t v = evalConst(op.expr);
        if (v > 15) rangeFail("'" + base + "' option " + std::to_string(v) + " is out of range 0..15");
        return v & 0xF;
    }

    // --- coprocessor -----------------------------------------------------------
    uint32_t coproc(const std::vector<Operand> &ops, size_t i) {
        std::string t = plainWord(ops.at(i));
        if (t.size() >= 2 && t.size() <= 3 && t[0] == 'p' && allDigits(t.substr(1))) {
            int n = std::stoi(t.substr(1));
            if (n <= 15) {
                if (n == 10 || n == 11) {
                    fail("coprocessors p10/p11 are the floating-point extension's space, which this ARMv7-M target doesn't include");
                }
                return static_cast<uint32_t>(n);
            }
        }
        operandFail(i, ops[i], "a coprocessor (p0-p15)");
    }

    uint32_t creg(const std::vector<Operand> &ops, size_t i) {
        std::string t = plainWord(ops.at(i));
        if (t.size() >= 2 && t.size() <= 3 && t[0] == 'c' && allDigits(t.substr(1))) {
            int n = std::stoi(t.substr(1));
            if (n <= 15) return static_cast<uint32_t>(n);
        }
        operandFail(i, ops[i], "a coprocessor register (c0-c15)");
    }

    void encodeLdcStc(uint32_t base, const std::vector<Operand> &ops) {
        if (ops.size() < 3) fail("'" + mn_ + "' takes 'coproc, crd, address'");
        uint32_t cp = coproc(ops, 0), crd = creg(ops, 1);
        bool load = (base & 0x10) != 0;
        Address a = parseAddress(ops, 2, false, true, true);
        if (a.literal || a.rn == 15) {
            if (!load) fail("'" + mn_ + "' has no PC-relative form");
            if (a.wb) fail("'" + mn_ + "' can't write back to pc");
        }
        int64_t off = a.offset;
        if (a.literal) {
            bool resolved = false;
            off = literalOffset(a, resolved);
        }
        // hw1 P (8), U (7), W (5); an `option` address is unindexed (P=0, U=1, W=0).
        uint32_t puw = 0x80, imm8 = static_cast<uint32_t>(off) & 0xFF;
        if (!a.option) {
            if (off < -1020 || off > 1020 || (off & 3)) {
                rangeFail("coprocessor offset " + std::to_string(off) + " must be a multiple of 4 in -1020..1020");
                off = 0;
            }
            imm8 = static_cast<uint32_t>(off < 0 ? -off : off) >> 2;
            puw = (a.pre ? 0x100u : 0) | (off >= 0 ? 0x80u : 0) | (a.wb ? 0x20u : 0);
        }
        emitW(base | puw | a.rn, (crd << 12) | (cp << 8) | imm8);
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::vector<int> itConds_;
    std::vector<char> wide_;
    std::string mn_;
    bool s_ = false;
    char q_ = 0;
    bool inIT_ = false;
    bool unresolved_ = false;
    bool grew_ = false;
    size_t lineIndex_ = 0;
    int iter_ = 0;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    std::unordered_set<std::string> ramLabels_;
    uint32_t ramOffset_ = 0;
    uint32_t ramBase_ = 0;
    bool inRam_ = false;
    int stage_ = 1;
    bool allowExternal_;
    ArmMDialect dialect_;
};

// Builds the format-neutral ObjectFile from a completed object-mode Assembler.
ObjectFile buildObjectFile(const Assembler &a, const ArmMDialect &dialect) {
    ObjectFile obj;
    obj.machineType = dialect.machineType;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());
    obj.dataSize = a.ramSize();

    for (const auto &kv : a.labels()) {
        if (a.isRamLabel(kv.first)) {
            obj.symbols.push_back({kv.first, kv.second - a.ramBase(), /*isDefined=*/true, /*isData=*/true});
        } else {
            obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
        }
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

std::string assembleArmM(const std::string &asmText, const ArmMDialect &dialect) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false, dialect);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleArmM(const std::string &asmText) { return assembleArmM(asmText, ArmMDialect{}); }

std::string assembleArmMDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal,
                                 const ArmMDialect &dialect) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal, dialect);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

std::string assembleArmMDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    return assembleArmMDebugMap(asmText, sourcePath, symbols, allowExternal, ArmMDialect{});
}

ObjectFile assembleArmMObject(const std::string &asmText, const ArmMDialect &dialect) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true, dialect);
    assembler.run(lines);
    return buildObjectFile(assembler, dialect);
}

ObjectFile assembleArmMObject(const std::string &asmText) { return assembleArmMObject(asmText, ArmMDialect{}); }

}  // namespace rcc
