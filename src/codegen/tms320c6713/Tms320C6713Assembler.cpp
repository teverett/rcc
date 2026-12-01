#include "Tms320C6713Assembler.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <string>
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

struct AsmError {
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError{msg}; }

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// --- Operands -------------------------------------------------------------------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind = SylKind::Number;
    std::string text;
    std::vector<Syllable> group;
};

// side 0 is the A register file, side 1 the B register file.
struct Reg {
    int side = -1;
    int num = -1;
    bool valid() const { return side >= 0; }
};

std::string regName(const Reg &r) { return std::string(r.side == 0 ? "A" : "B") + std::to_string(r.num); }

// Returns an invalid Reg for anything that is not a register name. A16-A31/B16-B31 exist only
// on the C64x, so naming one is an error rather than a symbol.
Reg parseReg(const std::string &text) {
    std::string s = toLower(text);
    if (s.size() < 2 || s.size() > 3 || (s[0] != 'a' && s[0] != 'b')) return {};
    for (size_t i = 1; i < s.size(); i++) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return {};
    }
    if (s.size() == 3 && s[1] == '0') return {};
    int n = std::atoi(s.c_str() + 1);
    if (n > 31) return {};
    if (n > 15) fail("register '" + text + "' exists only on the C64x; the TMS320C6713 has A0-A15 and B0-B15");
    return {s[0] == 'a' ? 0 : 1, n};
}

struct MemRef {
    char pre = 0;   // 0 (`*R`), '+', '-', 'I' (`*++R`), 'D' (`*--R`)
    char post = 0;  // 0, 'I' (`*R++`), 'D' (`*R--`)
    Reg base;
    enum OffsetKind { None, Scaled, Bytes } offsetKind = None;
    Reg offsetReg;
    std::vector<Syllable> offsetExpr;
};

struct Operand {
    enum Kind { Register, Pair, Value, Memory } kind = Value;
    Reg reg;  // Register; the even (low) register of a Pair
    std::vector<Syllable> expr;
    MemRef mem;
};

struct UnitSpec {
    char unit = 0;  // 'l', 's', 'm', 'd', or 0 when none was written
    int side = -1;  // 0 for .X1, 1 for .X2, -1 when the number was left out
    bool cross = false;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, Dh, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<std::vector<Syllable>> exprList;
    std::string mnemonic;
    UnitSpec unit;
    bool predicated = false;
    int creg = 0;
    int z = 0;
    std::vector<Operand> operands;
    int srcLine = 0;
    std::string text;
};

std::vector<Syllable> exprToSyllables(RccAsmParser::ExprContext *ctx) {
    std::vector<Syllable> result;
    for (auto *syl : ctx->syllable()) {
        char sign = 0;
        if (auto *s = syl->sign()) sign = s->PLUS() ? '+' : '-';
        auto *atom = syl->atom();
        Syllable out;
        out.sign = sign;
        if (atom->expr() != nullptr) {
            out.kind = SylKind::Group;
            out.group = exprToSyllables(atom->expr());
        } else if (atom->NUMBER()) {
            out.kind = SylKind::Number;
            out.text = atom->NUMBER()->getText();
        } else {
            out.kind = SylKind::Symbol;
            out.text = atom->IDENT()->getText();
        }
        result.push_back(std::move(out));
    }
    return result;
}

void rejectRegistersIn(const std::vector<Syllable> &syls) {
    for (const auto &s : syls) {
        if (s.kind == SylKind::Group) rejectRegistersIn(s.group);
        if (s.kind == SylKind::Symbol && parseReg(s.text).valid()) {
            fail("register '" + s.text + "' can't be used inside an expression");
        }
    }
}

// Parses `.L1`, `.S2X`, `.M`, `.D2` and so on. C64x unit spellings (`.D1T2`) are rejected.
bool parseUnit(const std::string &text, UnitSpec &out) {
    std::string s = toLower(text);
    if (s.size() < 2 || s[0] != '.') return false;
    char u = s[1];
    if (u != 'l' && u != 's' && u != 'm' && u != 'd') return false;
    size_t i = 2;
    UnitSpec spec;
    spec.unit = u;
    if (i < s.size() && (s[i] == '1' || s[i] == '2')) spec.side = s[i++] - '1';
    if (i + 1 == s.size() && s[i] == 'x') {
        if (u == 'd') fail("unit '" + text + "': the .D units have no cross path");
        if (spec.side < 0) fail("unit '" + text + "' needs a side number before 'X'");
        spec.cross = true;
        i++;
    }
    if (u == 'd' && spec.side >= 0 && i + 2 == s.size() && s[i] == 't' && (s[i + 1] == '1' || s[i + 1] == '2')) {
        fail("unit '" + text + "' is a C64x data-path spelling; use .D1 or .D2");
    }
    if (i != s.size()) return false;
    out = spec;
    return true;
}

Operand buildMemRef(RccAsmParser::MemRefContext *ctx) {
    Operand op;
    op.kind = Operand::Memory;
    MemRef &m = op.mem;
    if (auto *pre = ctx->pre) {
        size_t n = pre->children.size();
        bool plus = pre->PLUS().size() > 0;
        m.pre = n == 2 ? (plus ? 'I' : 'D') : (plus ? '+' : '-');
    }
    if (auto *post = ctx->post) m.post = post->PLUS().size() > 0 ? 'I' : 'D';
    if (m.pre != 0 && m.post != 0) fail("a memory operand can't both pre- and post-modify its base register");
    m.base = parseReg(ctx->base->getText());
    if (!m.base.valid()) fail("memory operand base '" + ctx->base->getText() + "' is not a register");
    RccAsmParser::ExprContext *off = ctx->scaled ? ctx->scaled : ctx->bytes;
    if (off != nullptr) {
        m.offsetKind = ctx->scaled ? MemRef::Scaled : MemRef::Bytes;
        std::vector<Syllable> syls = exprToSyllables(off);
        if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
            Reg r = parseReg(syls[0].text);
            if (r.valid()) {
                if (m.offsetKind == MemRef::Bytes) fail("a register offset is written in brackets, not parentheses");
                m.offsetReg = r;
                return op;
            }
        }
        rejectRegistersIn(syls);
        m.offsetExpr = std::move(syls);
    }
    return op;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) {
        fail("a bracketed operand isn't part of this target's dialect - memory operands start with '*' "
             "(`*B4`, `*+B4[2]`) and a predicate goes before the mnemonic (`[B0] ADD ...`)");
    }
    if (ctx->memRef()) return buildMemRef(ctx->memRef());
    if (ctx->pairHi) {
        Reg hi = parseReg(ctx->pairHi->getText());
        Reg lo = parseReg(ctx->pairLo->getText());
        std::string text = ctx->pairHi->getText() + ":" + ctx->pairLo->getText();
        if (!hi.valid() || !lo.valid()) fail("register pair '" + text + "' needs two register names");
        if (hi.side != lo.side || lo.num % 2 != 0 || hi.num != lo.num + 1) {
            fail("register pair '" + text + "' must be an odd:even pair on one side, such as A1:A0 or B5:B4");
        }
        Operand op;
        op.kind = Operand::Pair;
        op.reg = lo;
        return op;
    }
    std::vector<Syllable> syls = exprToSyllables(ctx->expr());
    Operand op;
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        Reg r = parseReg(syls[0].text);
        if (r.valid()) {
            op.kind = Operand::Register;
            op.reg = r;
            return op;
        }
    }
    rejectRegistersIn(syls);
    op.kind = Operand::Value;
    op.expr = std::move(syls);
    return op;
}

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    if (srcLine <= 0) return msg + (text.empty() ? "" : " in '" + text + "'");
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
        if (src > 0) throw std::runtime_error(withSourceLine(src, "", "syntax error: " + msg));
        throw std::runtime_error("Tms320C6713Assembler: " + std::to_string(line) + ":" + std::to_string(col) + ": " +
                                 msg);
    }

   private:
    const std::vector<int> &srcLines_;
};

// Predicate registers of the C62x/C67x creg field. A0 (creg 6) is C64x-only.
void parsePredicate(RccAsmParser::PredicateContext *ctx, Line &line) {
    std::string name = toLower(ctx->IDENT()->getText());
    static const std::unordered_map<std::string, int> cregs = {
        {"b0", 1}, {"b1", 2}, {"b2", 3}, {"a1", 4}, {"a2", 5}};
    auto it = cregs.find(name);
    if (it == cregs.end()) {
        if (name == "a0") fail("predicate register A0 exists only on the C64x; use B0, B1, B2, A1 or A2");
        fail("'" + ctx->IDENT()->getText() + "' can't be a predicate; use B0, B1, B2, A1 or A2");
    }
    line.predicated = true;
    line.creg = it->second;
    line.z = ctx->BANG() ? 1 : 0;
}

void checkMnemonic(const std::string &mn);

void buildLine(RccAsmParser::LineContext *ctx, Line &line) {
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());
    if (ctx->PARALLEL()) {
        fail("parallel execute packets ('||') aren't supported: every instruction is its own execute packet");
    }
    auto *stmt = ctx->statement();
    if (ctx->predicate() && stmt == nullptr) fail("a predicate needs an instruction after it");
    if (stmt == nullptr) return;
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        if (ctx->predicate()) fail("a predicate can't apply to an assignment");
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        std::vector<Syllable> syls = exprToSyllables(assign->rhs);
        rejectRegistersIn(syls);
        line.exprList.push_back(std::move(syls));
        return;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) fail("'times' isn't part of this target's dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org" || mnemonic == "dw" || mnemonic == "db" || mnemonic == "dh" || mnemonic == "__line") {
        if (ctx->predicate()) fail("a predicate can't apply to '" + mnemonic + "'");
        for (auto *op : instr->operand()) {
            if (op->expr() == nullptr || op->size) fail("'" + mnemonic + "' takes plain numeric operands");
            std::vector<Syllable> syls = exprToSyllables(op->expr());
            rejectRegistersIn(syls);
            line.exprList.push_back(std::move(syls));
        }
        if (mnemonic == "org") {
            if (line.exprList.size() != 1) fail("'org' takes exactly one address");
            line.kind = Line::Org;
        } else if (mnemonic == "__line") {
            const auto &e = line.exprList;
            if (e.size() != 1 || e[0].size() != 1 || e[0][0].kind != SylKind::Number || e[0][0].sign != 0) {
                fail("__line takes exactly one bare non-negative number");
            }
            line.kind = Line::DebugLine;
            line.debugLine = std::atoi(e[0][0].text.c_str());
        } else {
            if (line.exprList.empty()) fail("'" + mnemonic + "' needs at least one value");
            line.kind = mnemonic == "dw" ? Line::Dw : mnemonic == "dh" ? Line::Dh : Line::Db;
        }
        return;
    }

    line.kind = Line::Instr;
    if (ctx->predicate()) parsePredicate(ctx->predicate(), line);
    // A unit may be glued to the mnemonic (`ADD.L2`) or written as its own word (`ADD .L2 ...`),
    // in which case the grammar sees it as the first operand's leading word.
    if (size_t dot = mnemonic.find('.'); dot != std::string::npos && dot > 0) {
        if (!parseUnit(mnemonic.substr(dot), line.unit)) fail("unknown functional unit '" + mnemonic.substr(dot) + "'");
        mnemonic = mnemonic.substr(0, dot);
    }
    line.mnemonic = mnemonic;
    checkMnemonic(mnemonic);
    auto ops = instr->operand();
    for (size_t i = 0; i < ops.size(); i++) {
        auto *op = ops[i];
        if (i == 0) {
            std::string lead;
            if (op->size) {
                lead = op->size->getText();
            } else if (op->expr() && !op->expr()->syllable().empty()) {
                auto *first = op->expr()->syllable(0);
                if (first->sign() == nullptr && first->atom()->IDENT()) lead = first->atom()->IDENT()->getText();
            }
            // A lone dotted word is an operand (a label such as `.Lend`); a dotted word followed
            // by more of the operand must be a unit.
            bool followed = op->size != nullptr || (op->expr() && op->expr()->syllable().size() > 1);
            UnitSpec spec;
            bool isUnit = !lead.empty() && lead[0] == '.' && parseUnit(lead, spec);
            if (!isUnit && followed && !lead.empty() && lead[0] == '.') fail("unknown functional unit '" + lead + "'");
            if (isUnit) {
                if (line.unit.unit != 0) fail("the functional unit is given twice");
                line.unit = spec;
                if (op->size) {
                    line.operands.push_back(buildOperand(op));
                    continue;
                }
                std::vector<Syllable> rest = exprToSyllables(op->expr());
                rest.erase(rest.begin());
                if (rest.empty()) continue;
                Operand o;
                if (rest.size() == 1 && rest[0].sign == 0 && rest[0].kind == SylKind::Symbol &&
                    parseReg(rest[0].text).valid()) {
                    o.kind = Operand::Register;
                    o.reg = parseReg(rest[0].text);
                } else {
                    rejectRegistersIn(rest);
                    o.kind = Operand::Value;
                    o.expr = std::move(rest);
                }
                line.operands.push_back(std::move(o));
                continue;
            }
        }
        if (op->size) fail("unexpected word '" + op->size->getText() + "' before an operand");
        line.operands.push_back(buildOperand(op));
    }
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
        antlr4::Token *last = nullptr;
        if (stmt) {
            last = stmt->getStop();
        } else if (lineCtx->predicate()) {
            last = lineCtx->predicate()->getStop();
        } else if (!lineCtx->label().empty()) {
            last = lineCtx->label().back()->getStop();
        } else if (lineCtx->PARALLEL()) {
            last = lineCtx->PARALLEL()->getSymbol();
        }
        std::string t = last ? input.getText(antlr4::misc::Interval(lineCtx->getStart()->getStartIndex(),
                                                                     last->getStopIndex()))
                             : std::string();
        Line line;
        try {
            buildLine(lineCtx, line);
        } catch (const AsmError &e) {
            throw std::runtime_error(withSourceLine(srcLine, t, e.msg));
        }
        line.srcLine = srcLine;
        line.text = t;
        lines.push_back(std::move(line));
    }
    return lines;
}

// --- Instruction table ----------------------------------------------------------------------
//
// One entry per operand form of a C62x/C67x instruction that executes on a .L, .S, .M or .D
// unit in the "1 or 2 sources" layout (SPRU733A appendices C-F). `sig` lists the operands in
// assembly order; each word is a kind followed by the fields it is encoded into:
//   r   register on the unit's side          xr  register on either side (cross path)
//   l   40-bit long register pair            dp  64-bit double register pair
//   xdp double pair on either side           dps double pair split into src2 (odd) and src1 (even)
//   s5  -16..15     s5n  negated into s5 (-15..16)     u5  0..31     u4  0..15
// and fields 1 (src1), 2 (src2), d (dst). `src1Fix` >= 0 fixes the src1 field for one-source forms.
struct Form {
    const char *mn;
    char unit;
    uint8_t op;
    const char *sig;
    int src1Fix;
};

const Form kForms[] = {
    {"abs", 'l', 0x1a, "xr2 rd", 0},
    {"abs", 'l', 0x38, "l2 ld", 0},
    {"absdp", 's', 0x2c, "dps dpd", -1},
    {"abssp", 's', 0x3c, "xr2 rd", 0},
    {"add", 'l', 0x03, "r1 xr2 rd", -1},
    {"add", 'l', 0x23, "r1 xr2 ld", -1},
    {"add", 'l', 0x21, "xr1 l2 ld", -1},
    {"add", 'l', 0x02, "s51 xr2 rd", -1},
    {"add", 'l', 0x20, "s51 l2 ld", -1},
    {"add", 's', 0x07, "r1 xr2 rd", -1},
    {"add", 's', 0x06, "s51 xr2 rd", -1},
    {"add", 'd', 0x10, "r2 r1 rd", -1},
    {"add", 'd', 0x12, "r2 u51 rd", -1},
    {"addab", 'd', 0x30, "r2 r1 rd", -1},
    {"addab", 'd', 0x32, "r2 u51 rd", -1},
    {"addad", 'd', 0x3c, "r2 r1 rd", -1},
    {"addad", 'd', 0x3d, "r2 u51 rd", -1},
    {"addah", 'd', 0x34, "r2 r1 rd", -1},
    {"addah", 'd', 0x36, "r2 u51 rd", -1},
    {"addaw", 'd', 0x38, "r2 r1 rd", -1},
    {"addaw", 'd', 0x3a, "r2 u51 rd", -1},
    {"adddp", 'l', 0x18, "dp1 xdp2 dpd", -1},
    {"addsp", 'l', 0x10, "r1 xr2 rd", -1},
    {"addu", 'l', 0x2b, "r1 xr2 ld", -1},
    {"addu", 'l', 0x29, "xr1 l2 ld", -1},
    {"add2", 's', 0x01, "r1 xr2 rd", -1},
    {"and", 'l', 0x7b, "r1 xr2 rd", -1},
    {"and", 'l', 0x7a, "s51 xr2 rd", -1},
    {"and", 's', 0x1f, "r1 xr2 rd", -1},
    {"and", 's', 0x1e, "s51 xr2 rd", -1},
    {"clr", 's', 0x3f, "xr2 r1 rd", -1},
    {"cmpeq", 'l', 0x53, "r1 xr2 rd", -1},
    {"cmpeq", 'l', 0x52, "s51 xr2 rd", -1},
    {"cmpeq", 'l', 0x51, "xr1 l2 rd", -1},
    {"cmpeq", 'l', 0x50, "s51 l2 rd", -1},
    {"cmpeqdp", 's', 0x28, "dp1 xdp2 rd", -1},
    {"cmpeqsp", 's', 0x38, "r1 xr2 rd", -1},
    {"cmpgt", 'l', 0x47, "r1 xr2 rd", -1},
    {"cmpgt", 'l', 0x46, "s51 xr2 rd", -1},
    {"cmpgt", 'l', 0x45, "xr1 l2 rd", -1},
    {"cmpgt", 'l', 0x44, "s51 l2 rd", -1},
    {"cmpgt", 'l', 0x57, "xr2 r1 rd", -1},
    {"cmpgt", 'l', 0x56, "xr2 s51 rd", -1},
    {"cmpgt", 'l', 0x55, "l2 xr1 rd", -1},
    {"cmpgt", 'l', 0x54, "l2 s51 rd", -1},
    {"cmpgtdp", 's', 0x29, "dp1 xdp2 rd", -1},
    {"cmpgtsp", 's', 0x39, "r1 xr2 rd", -1},
    {"cmpgtu", 'l', 0x4f, "r1 xr2 rd", -1},
    {"cmpgtu", 'l', 0x4e, "u41 xr2 rd", -1},
    {"cmpgtu", 'l', 0x4d, "xr1 l2 rd", -1},
    {"cmpgtu", 'l', 0x4c, "u41 l2 rd", -1},
    {"cmplt", 'l', 0x57, "r1 xr2 rd", -1},
    {"cmplt", 'l', 0x56, "s51 xr2 rd", -1},
    {"cmplt", 'l', 0x55, "xr1 l2 rd", -1},
    {"cmplt", 'l', 0x54, "s51 l2 rd", -1},
    {"cmplt", 'l', 0x47, "xr2 r1 rd", -1},
    {"cmplt", 'l', 0x46, "xr2 s51 rd", -1},
    {"cmplt", 'l', 0x45, "l2 xr1 rd", -1},
    {"cmplt", 'l', 0x44, "l2 s51 rd", -1},
    {"cmpltdp", 's', 0x2a, "dp1 xdp2 rd", -1},
    {"cmpltsp", 's', 0x3a, "r1 xr2 rd", -1},
    {"cmpltu", 'l', 0x5f, "r1 xr2 rd", -1},
    {"cmpltu", 'l', 0x5e, "u41 xr2 rd", -1},
    {"cmpltu", 'l', 0x5d, "xr1 l2 rd", -1},
    {"cmpltu", 'l', 0x5c, "u41 l2 rd", -1},
    {"dpint", 'l', 0x08, "dps rd", -1},
    {"dpsp", 'l', 0x09, "dps rd", -1},
    {"dptrunc", 'l', 0x01, "dps rd", -1},
    {"ext", 's', 0x2f, "xr2 r1 rd", -1},
    {"extu", 's', 0x2b, "xr2 r1 rd", -1},
    {"intdp", 'l', 0x39, "xr2 dpd", 0},
    {"intdpu", 'l', 0x3b, "xr2 dpd", 0},
    {"intsp", 'l', 0x4a, "xr2 rd", 0},
    {"intspu", 'l', 0x49, "xr2 rd", 0},
    {"lmbd", 'l', 0x6b, "r1 xr2 rd", -1},
    {"lmbd", 'l', 0x6a, "s51 xr2 rd", -1},
    {"mpy", 'm', 0x19, "r1 xr2 rd", -1},
    {"mpy", 'm', 0x18, "s51 xr2 rd", -1},
    {"mpydp", 'm', 0x0e, "dp1 xdp2 dpd", -1},
    {"mpyh", 'm', 0x01, "r1 xr2 rd", -1},
    {"mpyhl", 'm', 0x09, "r1 xr2 rd", -1},
    {"mpyhlu", 'm', 0x0f, "r1 xr2 rd", -1},
    {"mpyhslu", 'm', 0x0b, "r1 xr2 rd", -1},
    {"mpyhsu", 'm', 0x03, "r1 xr2 rd", -1},
    {"mpyhu", 'm', 0x07, "r1 xr2 rd", -1},
    {"mpyhuls", 'm', 0x0d, "r1 xr2 rd", -1},
    {"mpyhus", 'm', 0x05, "r1 xr2 rd", -1},
    {"mpyi", 'm', 0x04, "r1 xr2 rd", -1},
    {"mpyi", 'm', 0x06, "s51 xr2 rd", -1},
    {"mpyid", 'm', 0x08, "r1 xr2 dpd", -1},
    {"mpyid", 'm', 0x0c, "s51 xr2 dpd", -1},
    {"mpylh", 'm', 0x11, "r1 xr2 rd", -1},
    {"mpylhu", 'm', 0x17, "r1 xr2 rd", -1},
    {"mpylshu", 'm', 0x13, "r1 xr2 rd", -1},
    {"mpyluhs", 'm', 0x15, "r1 xr2 rd", -1},
    {"mpysp", 'm', 0x1c, "r1 xr2 rd", -1},
    {"mpysu", 'm', 0x1b, "r1 xr2 rd", -1},
    {"mpysu", 'm', 0x1e, "s51 xr2 rd", -1},
    {"mpyu", 'm', 0x1f, "r1 xr2 rd", -1},
    {"mpyus", 'm', 0x1d, "r1 xr2 rd", -1},
    // MV, NEG, NOT and ZERO are the pseudo-operations SPRU733A defines, encoded with the
    // opfields its own MV/NEG/NOT/ZERO pages list.
    {"mv", 'l', 0x02, "xr2 rd", 0},
    {"mv", 'l', 0x20, "l2 ld", 0},
    {"mv", 's', 0x06, "xr2 rd", 0},
    {"mv", 'd', 0x12, "r2 rd", 0},
    {"neg", 'l', 0x06, "xr2 rd", 0},
    {"neg", 'l', 0x24, "l2 ld", 0},
    {"neg", 's', 0x16, "xr2 rd", 0},
    {"norm", 'l', 0x63, "xr2 rd", 0},
    {"norm", 'l', 0x60, "l2 rd", 0},
    {"not", 'l', 0x6e, "xr2 rd", 0x1f},
    {"not", 's', 0x0a, "xr2 rd", 0x1f},
    {"or", 'l', 0x7f, "r1 xr2 rd", -1},
    {"or", 'l', 0x7e, "s51 xr2 rd", -1},
    {"or", 's', 0x1b, "r1 xr2 rd", -1},
    {"or", 's', 0x1a, "s51 xr2 rd", -1},
    {"rcpdp", 's', 0x2d, "dps dpd", -1},
    {"rcpsp", 's', 0x3d, "xr2 rd", 0},
    {"rsqrdp", 's', 0x2e, "dps dpd", -1},
    {"rsqrsp", 's', 0x3e, "xr2 rd", 0},
    {"sadd", 'l', 0x13, "r1 xr2 rd", -1},
    {"sadd", 'l', 0x31, "xr1 l2 ld", -1},
    {"sadd", 'l', 0x12, "s51 xr2 rd", -1},
    {"sadd", 'l', 0x30, "s51 l2 ld", -1},
    {"sat", 'l', 0x40, "l2 rd", 0},
    {"set", 's', 0x3b, "xr2 r1 rd", -1},
    {"shl", 's', 0x33, "xr2 r1 rd", -1},
    {"shl", 's', 0x31, "l2 r1 ld", -1},
    {"shl", 's', 0x13, "xr2 r1 ld", -1},
    {"shl", 's', 0x32, "xr2 u51 rd", -1},
    {"shl", 's', 0x30, "l2 u51 ld", -1},
    {"shl", 's', 0x12, "xr2 u51 ld", -1},
    {"shr", 's', 0x37, "xr2 r1 rd", -1},
    {"shr", 's', 0x35, "l2 r1 ld", -1},
    {"shr", 's', 0x36, "xr2 u51 rd", -1},
    {"shr", 's', 0x34, "l2 u51 ld", -1},
    {"shru", 's', 0x27, "xr2 r1 rd", -1},
    {"shru", 's', 0x25, "l2 r1 ld", -1},
    {"shru", 's', 0x26, "xr2 u51 rd", -1},
    {"shru", 's', 0x24, "l2 u51 ld", -1},
    {"smpy", 'm', 0x1a, "r1 xr2 rd", -1},
    {"smpyh", 'm', 0x02, "r1 xr2 rd", -1},
    {"smpyhl", 'm', 0x0a, "r1 xr2 rd", -1},
    {"smpylh", 'm', 0x12, "r1 xr2 rd", -1},
    {"spdp", 's', 0x02, "xr2 dpd", 0},
    {"spint", 'l', 0x0a, "xr2 rd", 0},
    {"sptrunc", 'l', 0x0b, "xr2 rd", 0},
    {"sshl", 's', 0x23, "xr2 r1 rd", -1},
    {"sshl", 's', 0x22, "xr2 u51 rd", -1},
    {"ssub", 'l', 0x0f, "r1 xr2 rd", -1},
    {"ssub", 'l', 0x1f, "xr1 r2 rd", -1},
    {"ssub", 'l', 0x0e, "s51 xr2 rd", -1},
    {"ssub", 'l', 0x2c, "s51 l2 ld", -1},
    {"sub", 'l', 0x07, "r1 xr2 rd", -1},
    {"sub", 'l', 0x17, "xr1 r2 rd", -1},
    {"sub", 'l', 0x27, "r1 xr2 ld", -1},
    {"sub", 'l', 0x37, "xr1 r2 ld", -1},
    {"sub", 'l', 0x06, "s51 xr2 rd", -1},
    {"sub", 'l', 0x24, "s51 l2 ld", -1},
    {"sub", 'l', 0x02, "xr2 s5n1 rd", -1},
    {"sub", 'l', 0x20, "l2 s5n1 ld", -1},
    {"sub", 's', 0x17, "r1 xr2 rd", -1},
    {"sub", 's', 0x16, "s51 xr2 rd", -1},
    {"sub", 's', 0x06, "xr2 s5n1 rd", -1},
    {"sub", 'd', 0x11, "r2 r1 rd", -1},
    {"sub", 'd', 0x13, "r2 u51 rd", -1},
    {"subab", 'd', 0x31, "r2 r1 rd", -1},
    {"subab", 'd', 0x33, "r2 u51 rd", -1},
    {"subah", 'd', 0x35, "r2 r1 rd", -1},
    {"subah", 'd', 0x37, "r2 u51 rd", -1},
    {"subaw", 'd', 0x39, "r2 r1 rd", -1},
    {"subaw", 'd', 0x3b, "r2 u51 rd", -1},
    {"subc", 'l', 0x4b, "r1 xr2 rd", -1},
    {"subdp", 'l', 0x19, "dp1 xdp2 dpd", -1},
    {"subdp", 'l', 0x1d, "xdp1 dp2 dpd", -1},
    {"subsp", 'l', 0x11, "r1 xr2 rd", -1},
    {"subsp", 'l', 0x15, "xr1 r2 rd", -1},
    {"subu", 'l', 0x2f, "r1 xr2 ld", -1},
    {"subu", 'l', 0x3f, "xr1 r2 ld", -1},
    {"sub2", 's', 0x11, "r1 xr2 rd", -1},
    {"xor", 'l', 0x6f, "r1 xr2 rd", -1},
    {"xor", 'l', 0x6e, "s51 xr2 rd", -1},
    {"xor", 's', 0x0b, "r1 xr2 rd", -1},
    {"xor", 's', 0x0a, "s51 xr2 rd", -1},
    {"zero", 'l', 0x17, "r12d", -1},
    {"zero", 'l', 0x37, "l12d", -1},
    {"zero", 's', 0x17, "r12d", -1},
    {"zero", 'd', 0x11, "r12d", -1},
};

// Instructions the C67x+ (not the C6713's C67x) adds: the .S-unit forms of ADDSP/ADDDP/SUBSP/
// SUBDP and the two mixed-precision multiplies (SPRU733A Table B-1, marked "C67x+ only").
bool isC67xPlusOnly(const std::string &mn, char unit) {
    if (mn == "mpyspdp" || mn == "mpysp2dp") return true;
    return unit == 's' && (mn == "addsp" || mn == "adddp" || mn == "subsp" || mn == "subdp");
}

// C64x/C64x+ mnemonics, rejected with a message naming the family rather than "unknown".
bool isC64xMnemonic(const std::string &mn) {
    static const std::unordered_set<std::string> names = {
        "abs2", "add4", "addkpc", "andn", "avg2", "avgu4", "bdec", "bitc4", "bitr", "bnop", "bpos",
        "callnop", "callp", "cmpeq2", "cmpeq4", "cmpgt2", "cmpgtu4", "cmplt2", "cmpltu4", "cmtl", "ddotp4",
        "ddotph2", "ddotph2r", "ddotpl2", "ddotpl2r", "deal", "dint", "dmv", "dotp2", "dotpn2", "dotpnrsu2",
        "dotpnrus2", "dotprsu2", "dotprus2", "dotpsu4", "dotpu4", "dotpus4", "dpack2", "dpackx2", "gmpy",
        "gmpy4", "ldndw", "ldnw", "ll", "max2", "maxu4", "min2", "minu4", "mpy2", "mpy2ir", "mpy32", "mpy32su",
        "mpy32u", "mpy32us", "mpyhi", "mpyhir", "mpyihl", "mpyihr", "mpyli", "mpylir", "mpysu4", "mpyu4",
        "mpyus4", "mvd", "mvk2", "pack2", "packh2", "packh4", "packhl2", "packl4", "packlh2", "rint", "rotl",
        "rpack2", "sadd2", "saddsu2", "saddsub", "saddsub2", "saddu4", "saddus2", "sl", "shfl", "shfl3",
        "shlmb", "shr2", "shrmb", "shru2", "smpy2", "smpy32", "spack2", "spacku4", "spkernel", "spkernelr",
        "sploop", "sploopd", "sploopw", "spmask", "spmaskr", "sshvl", "sshvr", "ssub2", "stdw", "stndw",
        "stnw", "sub4", "subabs4", "swap2", "swap4", "swe", "swenr", "unpkhu4", "unpklu4", "xormpy", "xpnd2",
        "xpnd4", "addsub", "addsub2", "dadd", "dadd2", "dsub", "dsub2"};
    return names.count(mn) > 0;
}

bool isFormMnemonic(const std::string &mn) {
    for (const Form &f : kForms) {
        if (mn == f.mn) return true;
    }
    return false;
}

// Rejects an unknown mnemonic, or one from another C6000 family member, before its operands are
// looked at.
void checkMnemonic(const std::string &mn) {
    static const std::unordered_set<std::string> special = {
        "nop", "idle", "mvk", "mvkl", "mvkh", "mvklh", "addk", "b",   "mvc", "ldb",  "ldbu",
        "ldh", "ldhu", "ldw", "lddw", "stb",  "sth",  "stw",  "clr", "ext", "extu", "set"};
    if (special.count(mn) || isFormMnemonic(mn)) return;
    if (isC67xPlusOnly(mn, 0)) fail("'" + mn + "' is a C67x+ instruction; the TMS320C6713 is a C67x");
    if (isC64xMnemonic(mn)) fail("'" + mn + "' is a C64x instruction; the TMS320C6713 is a C67x");
    fail("unknown instruction '" + mn + "'");
}

// Control registers the C67x's MVC can name (SPRU733A Table 3-21): address, readable, writable.
struct ControlReg {
    uint32_t addr;
    bool readable;
    bool writable;
};

const ControlReg *findControlReg(const std::string &lower) {
    static const std::unordered_map<std::string, ControlReg> regs = {
        {"amr", {0x00, true, true}},   {"csr", {0x01, true, true}},    {"ifr", {0x02, true, false}},
        {"isr", {0x02, false, true}},  {"icr", {0x03, false, true}},   {"ier", {0x04, true, true}},
        {"istp", {0x05, true, true}},  {"irp", {0x06, true, true}},    {"nrp", {0x07, true, true}},
        {"pce1", {0x10, true, false}}, {"fadcr", {0x12, true, true}},  {"faucr", {0x13, true, true}},
        {"fmcr", {0x14, true, true}},
    };
    auto it = regs.find(lower);
    return it == regs.end() ? nullptr : &it->second;
}

bool isBareSymbol(const Operand &op, std::string &lowerName) {
    if (op.kind != Operand::Value || op.expr.size() != 1 || op.expr[0].sign != 0 ||
        op.expr[0].kind != SylKind::Symbol) {
        return false;
    }
    lowerName = toLower(op.expr[0].text);
    return true;
}

// --- Two-pass assembly ----------------------------------------------------------------------
class Assembler {
   public:
    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        debugLines_.clear();
        defined_.clear();
        offset_ = 0;
        orgBase_ = 0;
        const Line *misaligner = nullptr;
        for (const auto &line : lines) {
            try {
                if (line.kind == Line::Instr && offset_ % 4 != 0) {
                    // Blame the asm-block data line that left the next instruction misaligned.
                    if (line.srcLine == 0 && misaligner != nullptr) {
                        throw std::runtime_error(withSourceLine(
                            misaligner->srcLine, misaligner->text,
                            "data here leaves the next instruction off a 4-byte boundary"));
                    }
                    fail("instruction is not on a 4-byte boundary");
                }
                processLine(line);
                if (line.kind == Line::Db || line.kind == Line::Dh) misaligner = offset_ % 4 != 0 ? &line : nullptr;
            } catch (const AsmError &e) {
                throw std::runtime_error(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void define(const std::string &name, uint32_t value) {
        if (!defined_.insert(name).second) fail("'" + name + "' is defined more than once");
        if (parseReg(name).valid()) fail("'" + name + "' is a register name and can't be a label");
        labels_[name] = value;
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) define(lbl, orgBase_ + offset_);
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                define(line.equateName, static_cast<uint32_t>(evalExpr(line.exprList.at(0))));
                return;
            case Line::Org:
                orgBase_ = static_cast<uint32_t>(evalExpr(line.exprList.at(0))) - offset_;
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit32(static_cast<uint32_t>(checkData(evalExpr(e), 32)));
                return;
            case Line::Dh:
                for (const auto &e : line.exprList) {
                    uint32_t v = static_cast<uint32_t>(checkData(evalExpr(e), 16));
                    emit8(static_cast<uint8_t>(v));
                    emit8(static_cast<uint8_t>(v >> 8));
                }
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emit8(static_cast<uint8_t>(checkData(evalExpr(e), 8)));
                return;
            case Line::Instr:
                emit32(encode(line));
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // A data value must fit its width as either a signed or an unsigned number.
    int64_t checkData(int64_t v, int bits) const {
        if (v < -(int64_t{1} << (bits - 1)) || v > (int64_t{1} << bits) - 1) {
            fail("value " + std::to_string(v) + " doesn't fit in " + std::to_string(bits) + " bits");
        }
        return v;
    }

    int64_t evalExpr(const std::vector<Syllable> &syls) const {
        int64_t total = 0;
        for (const auto &syl : syls) {
            int64_t v = resolveSyllable(syl);
            total = syl.sign == '-' ? total - v : total + v;
            if (total < -(int64_t{1} << 40) || total > (int64_t{1} << 40)) fail("expression value out of range");
        }
        return total;
    }

    int64_t resolveSyllable(const Syllable &syl) const {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            errno = 0;
            unsigned long long v = (t.size() > 2 && (t[1] == 'x' || t[1] == 'X')) ? std::strtoull(t.c_str() + 2, nullptr, 16)
                                                                                   : std::strtoull(t.c_str(), nullptr, 10);
            if (errno != 0 || v > 0xFFFFFFFFull) fail("number '" + t + "' doesn't fit in 32 bits");
            return static_cast<int64_t>(v);
        }
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) return it->second;
        if (stage_ == 2) fail("undefined symbol '" + syl.text + "'");
        return 0;
    }

    void emit8(uint8_t v) {
        bytes_.push_back(v);
        offset_ += 1;
    }
    void emit32(uint32_t v) {
        for (int i = 0; i < 4; i++) emit8(static_cast<uint8_t>(v >> (8 * i)));
    }

    uint32_t here() const { return orgBase_ + offset_; }

    // --- Instruction encoding -----------------------------------------------------------------

    static uint32_t condBits(const Line &line) {
        return (static_cast<uint32_t>(line.creg) << 29) | (static_cast<uint32_t>(line.z) << 28);
    }

    static void requireCount(const Line &line, size_t n) {
        if (line.operands.size() != n) {
            fail("'" + line.mnemonic + "' takes " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", not " +
                 std::to_string(line.operands.size()));
        }
    }

    static void requireUnit(const Line &line, char unit, int onlySide = -1) {
        const UnitSpec &u = line.unit;
        if (u.unit != 0 && u.unit != unit) {
            fail("'" + line.mnemonic + "' doesn't execute on a ." + std::string(1, static_cast<char>(std::toupper(u.unit))) +
                 " unit");
        }
        if (onlySide >= 0 && u.side >= 0 && u.side != onlySide) {
            fail("'" + line.mnemonic + "' executes only on ." + std::string(1, static_cast<char>(std::toupper(unit))) +
                 std::to_string(onlySide + 1));
        }
    }

    Reg requireReg(const Operand &op, const Line &line, const char *what) const {
        if (op.kind != Operand::Register) fail("'" + line.mnemonic + "' needs a register as its " + what);
        return op.reg;
    }

    int64_t constValue(const Operand &op, const Line &line, const char *what) const {
        if (op.kind != Operand::Value) fail("'" + line.mnemonic + "' needs a constant as its " + what);
        return evalExpr(op.expr);
    }

    uint32_t encode(const Line &line) {
        const std::string &mn = line.mnemonic;
        if (mn == "nop" || mn == "idle") return encodeNop(line);
        if (mn == "mvk" || mn == "mvkl" || mn == "mvkh" || mn == "mvklh") return encodeMvk(line);
        if (mn == "addk") return encodeAddk(line);
        if (mn == "b") return encodeBranch(line);
        if (mn == "mvc") return encodeMvc(line);
        if (mn == "ldb" || mn == "ldbu" || mn == "ldh" || mn == "ldhu" || mn == "ldw" || mn == "lddw" || mn == "stb" ||
            mn == "sth" || mn == "stw") {
            return encodeLoadStore(line);
        }
        if ((mn == "clr" || mn == "ext" || mn == "extu" || mn == "set") && line.operands.size() == 4) {
            return encodeField(line);
        }
        if (isC67xPlusOnly(mn, line.unit.unit)) {
            fail("'" + mn + "'" + (line.unit.unit == 's' ? " on a .S unit" : "") +
                 " is a C67x+ instruction; the TMS320C6713 is a C67x");
        }
        return encodeForm(line);
    }

    uint32_t encodeNop(const Line &line) {
        if (line.predicated) fail("'" + line.mnemonic + "' can't be predicated");
        if (line.unit.unit != 0) fail("'" + line.mnemonic + "' takes no functional unit");
        if (line.mnemonic == "idle") {
            requireCount(line, 0);
            return 0xFu << 13;
        }
        if (line.operands.empty()) return 0;
        requireCount(line, 1);
        int64_t n = constValue(line.operands[0], line, "cycle count");
        if (n < 1 || n > 9) fail("NOP cycle count " + std::to_string(n) + " is out of range (1..9)");
        return static_cast<uint32_t>(n - 1) << 13;
    }

    // MVK takes a signed 16-bit constant; MVKL takes the low and MVKH the high half of any 32-bit
    // value; MVKLH puts a 16-bit constant in the high half (SPRU733A MVK/MVKH/MVKLH/MVKL pages).
    uint32_t encodeMvk(const Line &line) {
        requireUnit(line, 's');
        requireCount(line, 2);
        const std::string &mn = line.mnemonic;
        if (line.operands[0].kind != Operand::Value) fail("'" + mn + "' needs a constant or label as its first operand");
        Reg dst = requireReg(line.operands[1], line, "destination");
        checkUnitSide(line, dst.side, false);
        int64_t v = evalExpr(line.operands[0].expr);
        uint32_t cst;
        if (mn == "mvk") {
            int64_t sv = v;
            if (sv >= 0xFFFF8000LL && sv <= 0xFFFFFFFFLL) sv -= 0x100000000LL;
            if (stage_ == 2 && (sv < -32768 || sv > 32767)) {
                fail("constant " + std::to_string(v) + " is out of MVK's signed 16-bit range; use MVKL and MVKH");
            }
            cst = static_cast<uint32_t>(sv) & 0xFFFFu;
        } else if (mn == "mvklh") {
            if (stage_ == 2 && (v < -32768 || v > 65535)) {
                fail("constant " + std::to_string(v) + " doesn't fit MVKLH's 16 bits");
            }
            cst = static_cast<uint32_t>(v) & 0xFFFFu;
        } else {
            if (stage_ == 2 && (v < -(int64_t{1} << 31) || v > 0xFFFFFFFFLL)) {
                fail("constant " + std::to_string(v) + " doesn't fit in 32 bits");
            }
            uint32_t full = static_cast<uint32_t>(v);
            cst = mn == "mvkh" ? (full >> 16) : (full & 0xFFFFu);
        }
        uint32_t h = (mn == "mvkh" || mn == "mvklh") ? 1 : 0;
        return condBits(line) | (static_cast<uint32_t>(dst.num) << 23) | (cst << 7) | (h << 6) | 0x28u |
               (static_cast<uint32_t>(dst.side) << 1);
    }

    uint32_t encodeAddk(const Line &line) {
        requireUnit(line, 's');
        requireCount(line, 2);
        int64_t v = constValue(line.operands[0], line, "first operand");
        Reg dst = requireReg(line.operands[1], line, "destination");
        checkUnitSide(line, dst.side, false);
        if (stage_ == 2 && (v < -32768 || v > 32767)) {
            fail("constant " + std::to_string(v) + " is out of ADDK's signed 16-bit range");
        }
        return condBits(line) | (static_cast<uint32_t>(dst.num) << 23) | ((static_cast<uint32_t>(v) & 0xFFFFu) << 7) |
               0x50u | (static_cast<uint32_t>(dst.side) << 1);
    }

    // `CLR/EXT/EXTU/SET src2, csta, cstb, dst` (SPRU733A F.3, field-operation format).
    uint32_t encodeField(const Line &line) {
        requireUnit(line, 's');
        static const std::unordered_map<std::string, uint32_t> ops = {{"extu", 0}, {"ext", 1}, {"set", 2}, {"clr", 3}};
        Reg src2 = requireReg(line.operands[0], line, "first operand");
        int64_t csta = constValue(line.operands[1], line, "second operand");
        int64_t cstb = constValue(line.operands[2], line, "third operand");
        Reg dst = requireReg(line.operands[3], line, "destination");
        checkUnitSide(line, dst.side, false);
        if (src2.side != dst.side) fail("'" + line.mnemonic + "' with constants has no cross path; " + regName(src2) +
                                         " and " + regName(dst) + " must be on one side");
        if (csta < 0 || csta > 31 || cstb < 0 || cstb > 31) {
            fail("'" + line.mnemonic + "' bit-field constants must be 0..31");
        }
        return condBits(line) | (static_cast<uint32_t>(dst.num) << 23) | (static_cast<uint32_t>(src2.num) << 18) |
               (static_cast<uint32_t>(csta) << 13) | (static_cast<uint32_t>(cstb) << 8) | (ops.at(line.mnemonic) << 6) |
               0x08u | (static_cast<uint32_t>(dst.side) << 1);
    }

    // `B label` (displacement relative to the fetch packet holding the branch), `B B3`/`B A3`
    // (register, .S2 only), `B IRP`, `B NRP` (.S2 only).
    uint32_t encodeBranch(const Line &line) {
        requireUnit(line, 's');
        requireCount(line, 1);
        const Operand &target = line.operands[0];
        std::string name;
        if (isBareSymbol(target, name) && (name == "irp" || name == "nrp") && labels_.count(target.expr[0].text) == 0) {
            requireUnit(line, 's', 1);
            if (line.unit.cross) fail("'B " + name + "' has no cross path");
            return condBits(line) | (name == "irp" ? 0x1800e0u : 0x1c00e0u) | 0x2u;
        }
        if (target.kind == Operand::Register) {
            requireUnit(line, 's', 1);
            uint32_t x = target.reg.side == 0 ? 1 : 0;
            checkCrossSpec(line, x != 0);
            return condBits(line) | (static_cast<uint32_t>(target.reg.num) << 18) | (x << 12) | 0x360u | 0x2u;
        }
        if (target.kind != Operand::Value) fail("'B' needs a label, a register, IRP or NRP");
        if (line.unit.cross) fail("a displacement branch has no cross path");
        int64_t dest = evalExpr(target.expr);
        int64_t pce1 = here() & ~uint32_t{31};
        int64_t diff = dest - pce1;
        if (stage_ == 2) {
            if (diff % 4 != 0) fail("branch target is not on a 4-byte boundary");
            if (diff / 4 < -(1 << 20) || diff / 4 > (1 << 20) - 1) fail("branch target out of the 21-bit range");
        }
        uint32_t side = line.unit.side >= 0 ? static_cast<uint32_t>(line.unit.side) : 1;
        return condBits(line) | ((static_cast<uint32_t>(diff / 4) & 0x1FFFFFu) << 7) | 0x10u | (side << 1);
    }

    uint32_t encodeMvc(const Line &line) {
        requireUnit(line, 's', 1);
        requireCount(line, 2);
        std::string name;
        if (isBareSymbol(line.operands[0], name) && findControlReg(name)) {
            const ControlReg *cr = findControlReg(name);
            if (!cr->readable) fail("control register '" + line.operands[0].expr[0].text + "' can't be read by MVC");
            if (line.unit.cross) fail("MVC from a control register has no cross path");
            Reg dst = requireReg(line.operands[1], line, "destination");
            if (dst.side != 1) fail("MVC from a control register writes only the B side (.S2)");
            return condBits(line) | (static_cast<uint32_t>(dst.num) << 23) | (cr->addr << 18) | (0x0fu << 6) | 0x20u |
                   0x2u;
        }
        if (isBareSymbol(line.operands[1], name) && findControlReg(name)) {
            const ControlReg *cr = findControlReg(name);
            if (!cr->writable) fail("control register '" + line.operands[1].expr[0].text + "' can't be written by MVC");
            Reg src = requireReg(line.operands[0], line, "source");
            uint32_t x = src.side == 0 ? 1 : 0;
            checkCrossSpec(line, x != 0);
            return condBits(line) | (cr->addr << 23) | (static_cast<uint32_t>(src.num) << 18) | (x << 12) |
                   (0x0eu << 6) | 0x20u | 0x2u;
        }
        fail("'MVC' needs a control register (AMR, CSR, IFR, ISR, ICR, IER, ISTP, IRP, NRP, PCE1, FADCR, FAUCR, "
             "FMCR) as one operand");
    }

    void checkCrossSpec(const Line &line, bool crossUsed) const {
        const UnitSpec &u = line.unit;
        if (u.cross && !crossUsed) fail("unit ." + unitText(u) + " names a cross path no operand uses");
        if (crossUsed && u.unit != 0 && u.side >= 0 && !u.cross) {
            fail("an operand comes from the other register file, so the unit must be written ." + unitText(u) + "X");
        }
    }

    static std::string unitText(const UnitSpec &u) {
        std::string s(1, static_cast<char>(std::toupper(u.unit)));
        if (u.side >= 0) s += std::to_string(u.side + 1);
        if (u.cross) s += "X";
        return s;
    }

    void checkUnitSide(const Line &line, int side, bool crossUsed) const {
        if (line.unit.side >= 0 && line.unit.side != side) {
            fail("the destination is on the " + std::string(side == 0 ? "A" : "B") + " side, but the unit is ." +
                 unitText(line.unit));
        }
        checkCrossSpec(line, crossUsed);
    }

    // Loads and stores: `LDx *mem, dst` / `STx src, *mem` (SPRU733A C.3 and the LD/ST pages).
    uint32_t encodeLoadStore(const Line &line) {
        const std::string &mn = line.mnemonic;
        static const std::unordered_map<std::string, std::pair<uint32_t, int>> ops = {
            {"ldbu", {1, 0}}, {"ldb", {2, 0}}, {"ldhu", {0, 1}}, {"ldh", {4, 1}}, {"ldw", {6, 2}},
            {"lddw", {6, 3}}, {"stb", {3, 0}}, {"sth", {5, 1}},  {"stw", {7, 2}}};
        auto [op, shift] = ops.at(mn);
        bool store = mn[0] == 's';
        requireUnit(line, 'd');
        if (line.unit.cross) fail("the .D units have no cross path");
        requireCount(line, 2);
        const Operand &memOp = store ? line.operands[1] : line.operands[0];
        const Operand &dataOp = store ? line.operands[0] : line.operands[1];
        if (memOp.kind != Operand::Memory) {
            fail("'" + mn + "' needs a '*' memory operand as its " + (store ? "second" : "first") + " operand");
        }
        Reg data;
        if (mn == "lddw") {
            if (dataOp.kind != Operand::Pair) fail("'lddw' loads into a register pair such as A5:A4");
            data = dataOp.reg;
        } else {
            data = requireReg(dataOp, line, store ? "source" : "destination");
        }
        const MemRef &m = memOp.mem;
        int dside = m.base.side;
        if (line.unit.side >= 0 && line.unit.side != dside) {
            fail("base register " + regName(m.base) + " is on the " + (dside == 0 ? "A" : "B") +
                 " side, so the unit must be .D" + std::to_string(dside + 1));
        }
        uint32_t r = mn == "lddw" ? 1 : 0;
        uint32_t common = condBits(line) | (static_cast<uint32_t>(data.num) << 23) | (op << 4) |
                          (static_cast<uint32_t>(data.side) << 1);

        if (m.offsetKind != MemRef::None && m.offsetReg.valid()) {
            if (m.pre == 0 && m.post == 0) fail("a register offset needs '+', '-', '++' or '--' in front of the base");
            if (m.offsetReg.side != dside) {
                fail("offset register " + regName(m.offsetReg) + " must be on the same side as base " + regName(m.base));
            }
            uint32_t mode = modeBits(m) | 0x4u;
            return common | (static_cast<uint32_t>(m.base.num) << 18) | (static_cast<uint32_t>(m.offsetReg.num) << 13) |
                   (mode << 9) | (r << 8) | (static_cast<uint32_t>(dside) << 7) | 0x4u;
        }

        int64_t scaled = 0;
        if (m.offsetKind == MemRef::None) {
            if (m.pre == '+' || m.pre == '-') fail("'*" + std::string(1, m.pre) + "R' needs an offset in [] or ()");
            scaled = (m.pre == 'I' || m.pre == 'D' || m.post != 0) ? 1 : 0;
        } else {
            if (m.pre == 0 && m.post == 0) fail("an offset needs '+', '-', '++' or '--' in front of the base");
            int64_t v = evalExpr(m.offsetExpr);
            if (m.offsetKind == MemRef::Bytes) {
                if (stage_ == 2 && v % (int64_t{1} << shift) != 0) {
                    fail("byte offset " + std::to_string(v) + " is not a multiple of the " +
                         std::to_string(1 << shift) + "-byte access size");
                }
                v >>= shift;
            }
            scaled = v;
        }
        if (stage_ == 2 && scaled < 0) fail("memory offset can't be negative; write '*-R[n]' instead");
        bool longForm = scaled > 31 && m.pre == '+' && m.base.side == 1 && (m.base.num == 14 || m.base.num == 15);
        if (longForm) {
            if (mn == "lddw") fail("'lddw' has no 15-bit offset form; its offset must be 0..31");
            if (line.unit.side == 0) fail("the 15-bit offset form executes only on .D2");
            if (stage_ == 2 && scaled > 0x7FFF) fail("memory offset " + std::to_string(scaled) + " is out of range (0..32767)");
            uint32_t y = m.base.num == 15 ? 1 : 0;
            return common | ((static_cast<uint32_t>(scaled) & 0x7FFFu) << 8) | (y << 7) | 0xcu;
        }
        if (stage_ == 2 && scaled > 31) {
            fail("memory offset " + std::to_string(scaled) +
                 " is out of range (0..31; only '*+B14[...]' and '*+B15[...]' reach 32767)");
        }
        uint32_t mode = modeBits(m);
        return common | (static_cast<uint32_t>(m.base.num) << 18) | ((static_cast<uint32_t>(scaled) & 0x1Fu) << 13) |
               (mode << 9) | (r << 8) | (static_cast<uint32_t>(dside) << 7) | 0x4u;
    }

    // SPRU733A Table C-3 mode field, without the register-offset bit (0x4).
    static uint32_t modeBits(const MemRef &m) {
        if (m.post == 'D') return 0xA;
        if (m.post == 'I') return 0xB;
        switch (m.pre) {
            case '-': return 0x0;
            case 'D': return 0x8;
            case 'I': return 0x9;
            default: return 0x1;  // '+' or plain `*R`
        }
    }

    struct SigItem {
        std::string kind;
        std::string fields;
    };

    static std::vector<SigItem> parseSig(const char *sig) {
        std::vector<SigItem> items;
        std::istringstream in(sig);
        std::string word;
        static const char *const kinds[] = {"xdp", "dps", "s5n", "dp", "xr", "s5", "u5", "u4", "r", "l"};
        while (in >> word) {
            for (const char *k : kinds) {
                if (word.compare(0, std::char_traits<char>::length(k), k) == 0) {
                    items.push_back({k, word.substr(std::char_traits<char>::length(k))});
                    break;
                }
            }
        }
        return items;
    }

    struct Match {
        bool ok = false;
        std::string error;
        int rank = 0;  // how far matching got, to pick the most useful error
        uint32_t word = 0;
    };

    Match tryForm(const Form &f, const Line &line) const {
        Match m;
        std::vector<SigItem> sig = parseSig(f.sig);
        if (line.operands.size() != sig.size()) {
            m.error = "'" + line.mnemonic + "' doesn't take " + std::to_string(line.operands.size()) + " operands";
            return m;
        }
        // Operand kinds first.
        for (size_t i = 0; i < sig.size(); i++) {
            const std::string &k = sig[i].kind;
            const Operand &op = line.operands[i];
            bool want_reg = k == "r" || k == "xr";
            bool want_pair = k == "l" || k == "dp" || k == "xdp" || k == "dps";
            bool want_const = !want_reg && !want_pair;
            if ((want_reg && op.kind != Operand::Register) || (want_pair && op.kind != Operand::Pair) ||
                (want_const && op.kind != Operand::Value)) {
                m.error = "no form of '" + line.mnemonic + "' takes these operand types";
                return m;
            }
        }
        m.rank = 1;
        int side = -1;
        for (size_t i = 0; i < sig.size(); i++) {
            if (sig[i].fields.find('d') != std::string::npos) side = line.operands[i].reg.side;
        }
        if (line.unit.side >= 0 && line.unit.side != side) {
            m.error = "the destination is on the " + std::string(side == 0 ? "A" : "B") + " side, but the unit is ." +
                      unitText(line.unit);
            return m;
        }
        m.rank = 2;
        uint32_t fields[3] = {0, 0, 0};  // src1, src2, dst
        uint32_t x = 0;
        auto put = [&](const std::string &flds, uint32_t v) {
            for (char c : flds) fields[c == '1' ? 0 : c == '2' ? 1 : 2] = v;
        };
        for (size_t i = 0; i < sig.size(); i++) {
            const std::string &k = sig[i].kind;
            const Operand &op = line.operands[i];
            if (op.kind == Operand::Register || op.kind == Operand::Pair) {
                if (op.reg.side != side) {
                    if (k == "xr" || k == "xdp") {
                        x = 1;
                    } else {
                        m.error = "operand " + std::to_string(i + 1) + " of '" + line.mnemonic +
                                  "' must be on the destination's side (only one source per instruction can use "
                                  "the cross path)";
                        return m;
                    }
                }
                if (k == "dps") {
                    fields[1] = static_cast<uint32_t>(op.reg.num + 1);
                    fields[0] = static_cast<uint32_t>(op.reg.num);
                } else {
                    put(sig[i].fields, static_cast<uint32_t>(op.reg.num));
                }
                continue;
            }
            int64_t v = evalExpr(op.expr);
            int64_t lo = 0, hi = 0;
            if (k == "s5") {
                lo = -16;
                hi = 15;
            } else if (k == "s5n") {
                lo = -15;
                hi = 16;
            } else if (k == "u5") {
                hi = 31;
            } else {
                hi = 15;
            }
            if (stage_ == 2 && (v < lo || v > hi)) {
                m.rank = 3;
                m.error = "constant " + std::to_string(v) + " is out of range (" + std::to_string(lo) + ".." +
                          std::to_string(hi) + ") for '" + line.mnemonic + "'";
                return m;
            }
            if (k == "s5n") v = -v;
            put(sig[i].fields, static_cast<uint32_t>(v) & 0x1Fu);
        }
        if (f.src1Fix >= 0) fields[0] = static_cast<uint32_t>(f.src1Fix);
        const UnitSpec &u = line.unit;
        if (u.cross && x == 0) {
            m.rank = 3;
            m.error = "unit ." + unitText(u) + " names a cross path no operand uses";
            return m;
        }
        if (x == 1 && u.unit != 0 && u.side >= 0 && !u.cross) {
            m.rank = 3;
            m.error = "an operand comes from the other register file, so the unit must be written ." + unitText(u) + "X";
            return m;
        }
        uint32_t word = condBits(line) | (fields[2] << 23) | (fields[1] << 18) | (fields[0] << 13) | (x << 12) |
                        (static_cast<uint32_t>(side) << 1);
        switch (f.unit) {
            case 'l': word |= (static_cast<uint32_t>(f.op) << 5) | 0x18u; break;
            case 's': word |= (static_cast<uint32_t>(f.op) << 6) | 0x20u; break;
            case 'm': word |= (static_cast<uint32_t>(f.op) << 7); break;
            default: word |= (static_cast<uint32_t>(f.op) << 7) | 0x40u; break;
        }
        m.ok = true;
        m.word = word;
        return m;
    }

    uint32_t encodeForm(const Line &line) const {
        bool unitKnown = false;
        Match best;
        best.rank = -1;
        for (const Form &f : kForms) {
            if (line.mnemonic != f.mn) continue;
            if (line.unit.unit != 0 && line.unit.unit != f.unit) continue;
            unitKnown = true;
            Match m = tryForm(f, line);
            if (m.ok) return m.word;
            if (m.rank > best.rank) best = m;
        }
        if (!unitKnown) {
            fail("'" + line.mnemonic + "' doesn't execute on a ." +
                 std::string(1, static_cast<char>(std::toupper(line.unit.unit))) + " unit");
        }
        fail(best.error);
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> defined_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
};

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the codegen's
// own debugSymbols_ collects.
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

std::string assembleTms320C6713(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler;
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleTms320C6713DebugMap(const std::string &asmText, const std::string &sourcePath,
                                         const std::vector<std::pair<std::string, bool>> &symbols) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler;
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
