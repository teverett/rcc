#include "W65816Assembler.h"

#include <algorithm>
#include <array>
#include <cstdint>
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

namespace rcc {

namespace {

struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("W65816Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ----------------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};
using Expr = std::vector<Syllable>;

// "s" is this dialect's third reserved index-register name (stack-relative addressing),
// alongside the 65C02 dialect's "a"/"x"/"y".
bool isRegisterName(const std::string &name) {
    std::string n = toLower(name);
    return n == "a" || n == "x" || n == "y" || n == "s";
}

bool isRegister(const Expr &e, const char *reg) {
    return e.size() == 1 && e[0].sign == 0 && e[0].kind == SylKind::Symbol && toLower(e[0].text) == reg;
}

// How one operand was written: a bare expression, a parenthesized group `(...)`  (indirect), or
// a bracketed group `[...]` (indirect long). The grammar gives brackets their own distinct
// operand alternative (unlike parens, which arrive as an ordinary nested `(expr)` atom inside a
// ordinary expr - see exprToSyllables()), so this dialect tells the two apart structurally
// instead of needing a separate suffix.
enum class OperandShape { Bare, Paren, Bracket };
struct Operand {
    OperandShape shape = OperandShape::Bare;
    Expr expr;  // Bare: the whole expression. Paren/Bracket: the inner expression.
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, RamBase, Ram, Db, DbLo, DbHi, Times, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<Expr> exprList;  // Equate/Org/RamBase/Ram (1)/Db/DbLo/DbHi (N)/Times' db value (0 or 1)
    std::string mnemonic;
    std::vector<Operand> operands;
    Expr timesCount;
    int srcLine = 0;
    std::string text;
};

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    if (srcLine <= 0) return text.empty() ? msg : msg + " in '" + text + "'";
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + (text.empty() ? "" : " in '" + text + "'");
}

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

Expr exprToSyllables(RccAsmParser::ExprContext *ctx) {
    Expr result;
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

// True for `e` being exactly one whole-expression parenthesized group, i.e. an operand written
// as `(...)` with nothing outside the parens - M65C02Assembler.cpp's own `isIndirect()`.
bool isWholeParenGroup(const Expr &e) {
    return e.size() == 1 && e[0].sign == 0 && e[0].kind == SylKind::Group;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) {
        Operand op;
        op.shape = OperandShape::Bracket;
        op.expr = exprToSyllables(ctx->expr());
        return op;
    }
    Expr e = exprToSyllables(ctx->expr());
    if (isWholeParenGroup(e)) {
        Operand op;
        op.shape = OperandShape::Paren;
        op.expr = e[0].group;
        return op;
    }
    Operand op;
    op.shape = OperandShape::Bare;
    op.expr = std::move(e);
    return op;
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
    if (auto *times = dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        line.kind = Line::Times;
        line.timesCount = exprToSyllables(times->count);
        if (toLower(times->mnemonic->getText()) != "db") fail("'times' only supports a 'db' body in this dialect");
        if (times->operand().size() > 1) fail("'times ... db' takes at most one value");
        for (auto *op : times->operand()) line.exprList.push_back(buildOperand(op).expr);
        return line;
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().size() != 1) fail("'org' needs one address operand");
        line.exprList.push_back(buildOperand(instr->operand(0)).expr);
        return line;
    }
    // `rambase`/`ram`: a second, independent location counter for this object's WRAM
    // reservations - see W65816Assembler.h's own comment and Z80Assembler.cpp's identical
    // `rambase`/`ram` pair, which this mirrors. A `ram` line emits no bytes at all; it only
    // advances that counter and, if labelled, binds its one label to the reservation's start.
    if (mnemonic == "rambase" || mnemonic == "ram") {
        line.kind = mnemonic == "ram" ? Line::Ram : Line::RamBase;
        if (instr->operand().size() != 1) fail("'" + mnemonic + "' needs one plain number operand");
        if (line.kind == Line::Ram && line.labels.size() != 1) {
            fail("'ram' reserves storage for exactly one label, so it needs one");
        }
        line.exprList.push_back(buildOperand(instr->operand(0)).expr);
        return line;
    }
    if (mnemonic == "db" || mnemonic == "dblo" || mnemonic == "dbhi") {
        line.kind = mnemonic == "db" ? Line::Db : mnemonic == "dblo" ? Line::DbLo : Line::DbHi;
        if (instr->operand().empty()) fail("'" + mnemonic + "' needs at least one value");
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op).expr);
        return line;
    }
    if (mnemonic == "__line") {
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) {
            fail("__line takes exactly one bare non-negative number");
        }
        Expr syls = exprToSyllables(instr->operand(0)->expr());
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

// --- The full WDC 65C816 instruction set ----------------------------------------

enum Mode {
    Imp,          // implied
    Acc,          // accumulator: `asl` or `asl a`
    Imm8,         // 8-bit immediate: `ldai8 v`
    Imm16,        // 16-bit immediate: `ldai v` (this backend's default/native width)
    Dp,           // direct page: `lda.z $10`
    DpX,          // `lda.z $10, x`
    DpY,          // `ldx.z $10, y`
    Abs,          // absolute: `lda $1000`
    AbsX,         // `lda $1000, x`
    AbsY,         // `lda $1000, y`
    AbsLong,      // absolute long (24-bit): `lda.l $7e0000`
    AbsLongX,     // `lda.l $7e0000, x`
    DpInd,        // `(d)`: `lda ($10)`
    DpIndX,       // `(d,x)`, written `(d+x)`: `lda ($10+x)`
    DpIndY,       // `(d),y`: `lda ($10), y`
    DpIndLong,    // `[d]`: `lda [$10]`
    DpIndLongY,   // `[d],y`: `lda [$10], y`
    AbsInd,       // `(a)`: `jmp ($1000)`
    AbsIndX,      // `(a,x)`, written `(a+x)`: `jmp ($1000+x)` / `jsr ($1000+x)`
    AbsIndLong,   // `[a]`: `jml [$1000]`
    StackRel,     // `d,s`: `lda 3, s`
    StackRelIndY,  // `(d,s),y`, written `(d+s), y`: `lda ($10+s), y`
    Rel8,         // branch: `beq label`
    Rel16,        // `brl label` / `per label`
    kModeCount
};

const char *modeName(Mode m) {
    switch (m) {
        case Imp: return "implied";
        case Acc: return "accumulator";
        case Imm8: return "8-bit immediate";
        case Imm16: return "16-bit immediate";
        case Dp: return "direct-page";
        case DpX: return "direct-page,X";
        case DpY: return "direct-page,Y";
        case Abs: return "absolute";
        case AbsX: return "absolute,X";
        case AbsY: return "absolute,Y";
        case AbsLong: return "absolute-long";
        case AbsLongX: return "absolute-long,X";
        case DpInd: return "(direct-page)";
        case DpIndX: return "(direct-page,X)";
        case DpIndY: return "(direct-page),Y";
        case DpIndLong: return "[direct-page]";
        case DpIndLongY: return "[direct-page],Y";
        case AbsInd: return "(absolute)";
        case AbsIndX: return "(absolute,X)";
        case AbsIndLong: return "[absolute]";
        case StackRel: return "stack-relative";
        case StackRelIndY: return "(stack-relative),Y";
        case Rel8: return "relative";
        case Rel16: return "relative-long";
        case kModeCount: break;
    }
    return "?";
}

using OpcodeRow = std::array<int, kModeCount>;

OpcodeRow row(std::initializer_list<std::pair<Mode, int>> modes) {
    OpcodeRow r;
    r.fill(-1);
    for (const auto &[m, op] : modes) r[m] = op;
    return r;
}

const std::unordered_map<std::string, OpcodeRow> &opcodeTable() {
    static const std::unordered_map<std::string, OpcodeRow> table = [] {
        std::unordered_map<std::string, OpcodeRow> t;

        // The eight ALU/load/store instructions share one addressing-mode layout, extended from
        // the 65C02's with the 65816's stack-relative, direct-page-indirect-long and absolute-
        // long modes (aaa<<5 | mode bits, same "aaa" group selector 6502/65C02 already uses).
        const std::pair<const char *, int> alu[] = {{"ora", 0x00}, {"and", 0x20}, {"eor", 0x40}, {"adc", 0x60},
                                                    {"sta", 0x80}, {"lda", 0xA0}, {"cmp", 0xC0}, {"sbc", 0xE0}};
        for (const auto &[name, base] : alu) {
            t[name] = row({{DpIndX, base | 0x01}, {StackRel, base | 0x03}, {Dp, base | 0x05},
                           {DpIndLong, base | 0x07}, {Imm16, base | 0x09}, {Abs, base | 0x0D},
                           {AbsLong, base | 0x0F}, {DpIndY, base | 0x11}, {DpInd, base | 0x12},
                           {StackRelIndY, base | 0x13}, {DpX, base | 0x15}, {DpIndLongY, base | 0x17},
                           {AbsY, base | 0x19}, {AbsX, base | 0x1D}, {AbsLongX, base | 0x1F}});
        }
        t["sta"][Imm16] = -1;  // 0x89 is BIT #imm

        const std::pair<const char *, int> shifts[] = {{"asl", 0x00}, {"rol", 0x20}, {"lsr", 0x40}, {"ror", 0x60}};
        for (const auto &[name, base] : shifts) {
            t[name] = row({{Dp, base | 0x06}, {Acc, base | 0x0A}, {Abs, base | 0x0E}, {DpX, base | 0x16},
                           {AbsX, base | 0x1E}});
        }
        t["inc"] = row({{Acc, 0x1A}, {Dp, 0xE6}, {DpX, 0xF6}, {Abs, 0xEE}, {AbsX, 0xFE}});
        t["dec"] = row({{Acc, 0x3A}, {Dp, 0xC6}, {DpX, 0xD6}, {Abs, 0xCE}, {AbsX, 0xDE}});
        t["ldx"] = row({{Imm16, 0xA2}, {Dp, 0xA6}, {DpY, 0xB6}, {Abs, 0xAE}, {AbsY, 0xBE}});
        t["ldy"] = row({{Imm16, 0xA0}, {Dp, 0xA4}, {DpX, 0xB4}, {Abs, 0xAC}, {AbsX, 0xBC}});
        t["stx"] = row({{Dp, 0x86}, {DpY, 0x96}, {Abs, 0x8E}});
        t["sty"] = row({{Dp, 0x84}, {DpX, 0x94}, {Abs, 0x8C}});
        t["stz"] = row({{Dp, 0x64}, {DpX, 0x74}, {Abs, 0x9C}, {AbsX, 0x9E}});
        t["cpx"] = row({{Imm16, 0xE0}, {Dp, 0xE4}, {Abs, 0xEC}});
        t["cpy"] = row({{Imm16, 0xC0}, {Dp, 0xC4}, {Abs, 0xCC}});
        t["bit"] = row({{Imm16, 0x89}, {Dp, 0x24}, {DpX, 0x34}, {Abs, 0x2C}, {AbsX, 0x3C}});
        t["tsb"] = row({{Dp, 0x04}, {Abs, 0x0C}});
        t["trb"] = row({{Dp, 0x14}, {Abs, 0x1C}});

        t["jmp"] = row({{Abs, 0x4C}, {AbsInd, 0x6C}, {AbsIndX, 0x7C}});
        t["jsr"] = row({{Abs, 0x20}, {AbsIndX, 0xFC}});
        t["jml"] = row({{AbsLong, 0x5C}, {AbsIndLong, 0xDC}});
        t["jsl"] = row({{AbsLong, 0x22}});

        const std::pair<const char *, int> branches[] = {{"bpl", 0x10}, {"bmi", 0x30}, {"bvc", 0x50},
                                                         {"bvs", 0x70}, {"bra", 0x80}, {"bcc", 0x90},
                                                         {"bcs", 0xB0}, {"bne", 0xD0}, {"beq", 0xF0}};
        for (const auto &[name, op] : branches) t[name] = row({{Rel8, op}});
        t["brl"] = row({{Rel16, 0x82}});
        t["per"] = row({{Rel16, 0x62}});

        const std::pair<const char *, int> implied[] = {
            {"php", 0x08}, {"clc", 0x18}, {"plp", 0x28}, {"sec", 0x38}, {"rti", 0x40}, {"pha", 0x48},
            {"cli", 0x58}, {"phy", 0x5A}, {"rts", 0x60}, {"pla", 0x68}, {"sei", 0x78}, {"ply", 0x7A},
            {"dey", 0x88}, {"txa", 0x8A}, {"tya", 0x98}, {"txs", 0x9A}, {"tay", 0xA8}, {"tax", 0xAA},
            {"clv", 0xB8}, {"tsx", 0xBA}, {"iny", 0xC8}, {"dex", 0xCA}, {"wai", 0xCB}, {"cld", 0xD8},
            {"phx", 0xDA}, {"stp", 0xDB}, {"inx", 0xE8}, {"nop", 0xEA}, {"sed", 0xF8}, {"plx", 0xFA},
            // 65816-only implied instructions.
            {"phd", 0x0B}, {"tcs", 0x1B}, {"pld", 0x2B}, {"phk", 0x4B}, {"tcd", 0x5B}, {"rtl", 0x6B},
            {"tdc", 0x7B}, {"phb", 0x8B}, {"txy", 0x9B}, {"plb", 0xAB}, {"tyx", 0xBB}, {"tsc", 0x3B},
            {"xba", 0xEB}, {"xce", 0xFB},
        };
        for (const auto &[name, op] : implied) t[name] = row({{Imp, op}});

        // BRK/COP/WDM: implied with an optional trailing literal signature byte (encodeInstr()
        // special-cases all three the same way M65C02Assembler.cpp's own BRK is handled).
        t["brk"] = row({{Imp, 0x00}});
        t["cop"] = row({{Imp, 0x02}});
        t["wdm"] = row({{Imp, 0x42}});

        // REP/SEP: one plain 8-bit mask operand (their only mode - encodeInstr() special-cases
        // both, so no `i`/`i8` suffix is needed).
        t["rep"] = row({{Imm8, 0xC2}});
        t["sep"] = row({{Imm8, 0xE2}});

        // PEA/PEI/PER: stack-push instructions whose *encoding* matches an existing addressing
        // mode's byte count exactly, so they reuse that mode's emit function even though they
        // don't address memory the way a data instruction does.
        t["pea"] = row({{Abs, 0xF4}});          // push a plain 16-bit value/address
        t["pei"] = row({{DpInd, 0xD4}});        // push the word stored at direct-page address `(d)`
        // per's Rel16 row is set above, alongside brl.

        // MVN/MVP: block move, two literal bank-byte operands (destination bank, source bank -
        // the order the opcode itself encodes them in). encodeInstr() special-cases both.
        t["mvn"] = row({{Imp, 0x54}});
        t["mvp"] = row({{Imp, 0x44}});

        // Real 65816 hardware uses the exact same opcode byte for an instruction's 8-bit and
        // 16-bit immediate form - only the operand's encoded length differs, chosen by the M/X
        // status flags at run time on real hardware, or by this dialect's `i`/`i8` mnemonic
        // suffix at assembly time (see splitMnemonic()). So every mnemonic that got an Imm16
        // slot above (every ALU op except STA, plus LDX/LDY/CPX/CPY/BIT) shares that same opcode
        // for Imm8 too; REP/SEP already have their own distinct Imm8-only opcode and are left
        // alone (their Imm16 slot is unset, so this loop skips them).
        for (auto &kv : t) {
            if (kv.second[Imm16] >= 0 && kv.second[Imm8] < 0) kv.second[Imm8] = kv.second[Imm16];
        }

        return t;
    }();
    return table;
}

// Every ALU mnemonic also has an explicit 8-bit-immediate spelling (`<op>i8`), produced by
// splitMnemonic() rather than stored directly in opcodeTable() - see below.
bool hasImm16(const OpcodeRow &row) { return row[Imm16] >= 0; }

// The mnemonic's base instruction plus whatever its spelling forces: `.z` (direct page), `.l`
// (absolute long), `i` (16-bit immediate, this backend's native width), `i8` (8-bit immediate,
// for code that explicitly narrows the M/X status flags).
struct Mnemonic {
    std::string base;
    bool directPage = false;
    bool absLong = false;
    bool imm16 = false;
    bool imm8 = false;
};

Mnemonic splitMnemonic(const std::string &m) {
    const auto &table = opcodeTable();
    if (table.count(m)) return {m};
    auto endsWith = [&](const std::string &s, const std::string &suffix) {
        return s.size() > suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    if (endsWith(m, ".z")) {
        std::string base = m.substr(0, m.size() - 2);
        if (table.count(base)) {
            Mnemonic r{base};
            r.directPage = true;
            return r;
        }
    }
    if (endsWith(m, ".l")) {
        std::string base = m.substr(0, m.size() - 2);
        if (table.count(base)) {
            Mnemonic r{base};
            r.absLong = true;
            return r;
        }
    }
    if (endsWith(m, "i8")) {
        std::string base = m.substr(0, m.size() - 2);
        auto it = table.find(base);
        if (it != table.end() && hasImm16(it->second)) {
            Mnemonic r{base};
            r.imm8 = true;
            return r;
        }
    }
    if (endsWith(m, "i")) {
        std::string base = m.substr(0, m.size() - 1);
        auto it = table.find(base);
        if (it != table.end() && hasImm16(it->second)) {
            Mnemonic r{base};
            r.imm16 = true;
            return r;
        }
    }
    fail("unknown instruction '" + m + "'");
}

// --- Two-pass assembly ----------------------------------------------------------

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t type;
};

struct Val {
    uint32_t v = 0;
    int localNet = 0;
    std::string localName;
    std::string external;
    int externalCount = 0;
    bool externalSubtracted = false;
    bool relocatable() const { return localNet != 0 || externalCount != 0; }
};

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
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    uint32_t ramSize() const { return ramCursor_; }
    bool isRamLabel(const std::string &name) const { return ramLabels_.count(name) != 0; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        definedThisPass_.clear();
        offset_ = 0;
        orgBase_ = 0;
        ramBase_ = 0;
        ramCursor_ = 0;
        for (const auto &line : lines) {
            try {
                processLine(line);
            } catch (const AsmError &e) {
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void define(const std::string &name, uint32_t value) {
        if (isRegisterName(name)) fail("'" + name + "' is a register name and can't be defined as a symbol");
        if (!definedThisPass_.insert(name).second) fail("symbol '" + name + "' is defined more than once");
        labels_[name] = value;
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            if (line.kind == Line::Ram) {
                define(lbl, ramBase_ + ramCursor_);
                ramLabels_.insert(lbl);
            } else {
                define(lbl, orgBase_ + offset_);
            }
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::RamBase:
                if (ramCursor_ != 0) fail("'rambase' must come before every 'ram' line");
                ramBase_ = constant(line.exprList.at(0), "'rambase' address");
                if (stage_ == 2 && allowExternal_ && ramBase_ != 0) {
                    fail("'rambase' can't be used in a relocatable object - the linker places its RAM");
                }
                return;
            case Line::Ram: {
                uint32_t size = constant(line.exprList.at(0), "'ram' byte count");
                if (size == 0 || size > 0x10000) fail("'ram' needs a byte count of 1-65536");
                ramCursor_ += size;
                if (stage_ == 2 && ramBase_ + ramCursor_ > 0x10000) {
                    fail("'ram' storage runs past the end of the 65816's 64KB bank-0 address space");
                }
                return;
            }
            case Line::Equate: {
                Val v = eval(line.exprList.at(0));
                if (stage_ == 2 && allowExternal_ && v.relocatable()) {
                    fail("'" + line.equateName + "' must be bound to a constant, not an address");
                }
                define(line.equateName, v.v);
                equates_.insert(line.equateName);
                return;
            }
            case Line::Org:
                orgBase_ = constant(line.exprList.at(0), "'org' address");
                return;
            case Line::Db:
                for (const auto &e : line.exprList) {
                    Val v = eval(e);
                    if (stage_ == 2 && allowExternal_ && v.relocatable()) {
                        fail("'db' value can't be an address - use dblo/dbhi for an address's low/high byte");
                    }
                    emit8(checkedByte(v.v, "'db' value"));
                }
                return;
            case Line::DbLo:
                for (const auto &e : line.exprList) emitImm16(e, false, "'dblo'");
                return;
            case Line::DbHi:
                for (const auto &e : line.exprList) emitImm16(e, true, "'dbhi'");
                return;
            case Line::Times: {
                uint32_t count = constant(line.timesCount, "'times' count");
                if (count > 0x10000) fail("'@' placement address is before the current position");
                uint8_t v = line.exprList.empty() ? 0 : checkedByte(constant(line.exprList[0], "'db' value"), "'db' value");
                for (uint32_t i = 0; i < count; i++) emit8(v);
                return;
            }
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // --- expressions ---------------------------------------------------------

    uint32_t parseNumber(const std::string &t) {
        unsigned long long n = 0;
        try {
            bool hex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
            n = hex ? std::stoull(t.substr(2), nullptr, 16) : std::stoull(t);
        } catch (const std::exception &) {
            fail("number '" + t + "' is too large");
        }
        if (n > 0xFFFFFFFFull) fail("number '" + t + "' is too large");
        return static_cast<uint32_t>(n);
    }

    void accumulate(const Expr &syls, int sign, Val &out) {
        for (const auto &syl : syls) {
            int s = syl.sign == '-' ? -sign : sign;
            uint32_t mag = 0;
            if (syl.kind == SylKind::Group) {
                accumulate(syl.group, s, out);
                continue;
            }
            if (syl.kind == SylKind::Number) {
                mag = parseNumber(syl.text);
            } else if (syl.text == "$" || syl.text == "$$") {
                mag = syl.text == "$" ? orgBase_ + offset_ : orgBase_;
                out.localNet += s;
            } else if (isRegisterName(syl.text)) {
                fail("register '" + syl.text + "' can't be used as a value here");
            } else if (auto it = labels_.find(syl.text); it != labels_.end()) {
                mag = it->second;
                if (!equates_.count(syl.text)) {
                    out.localNet += s;
                    if (s > 0) out.localName = syl.text;
                }
            } else if (stage_ == 2) {
                if (!allowExternal_) fail("undefined symbol '" + syl.text + "'");
                out.externalCount++;
                out.external = syl.text;
                if (s < 0) out.externalSubtracted = true;
            }
            out.v += s > 0 ? mag : 0u - mag;
        }
    }

    Val eval(const Expr &e) {
        Val v;
        accumulate(e, 1, v);
        return v;
    }

    uint32_t constant(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2 && allowExternal_ && v.relocatable()) fail(what + " must be a constant, not an address");
        return v.v;
    }

    void checkRelocatable(const Val &v) {
        if (v.externalCount > 1) fail("only one external symbol may appear in an address expression");
        if (v.externalSubtracted) fail("external symbol '" + v.external + "' can't be subtracted");
        if (v.localNet != 0 && v.localNet != 1) fail("can't patch an expression that counts a local address " +
                                                     std::to_string(v.localNet) + " times");
        if (v.localNet == 1 && v.externalCount == 1) {
            fail("expression adds a local address to external symbol '" + v.external + "'");
        }
    }

    static bool fitsSigned16OrUnsigned16(uint32_t v) { return v <= 0xFFFF || v >= 0xFFFF8000u; }
    static bool fitsSigned24OrUnsigned24(uint32_t v) { return v <= 0xFFFFFF || v >= 0xFF800000u; }

    uint8_t checkedByte(uint32_t v, const std::string &what) {
        if (stage_ == 2 && v > 0xFF && v < 0xFFFFFF80u) {
            fail(what + " " + std::to_string(static_cast<int32_t>(v)) + " doesn't fit in a byte (-128..255)");
        }
        return static_cast<uint8_t>(v & 0xFF);
    }

    // --- byte emission -------------------------------------------------------

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }

    void emitAbs16(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_) {
                checkRelocatable(v);
                if (v.localNet == 1) relocations_.push_back({offset_, "..", kW65816RelocAbs16});
                if (v.externalCount == 1) relocations_.push_back({offset_, v.external, kW65816RelocAbs16});
            }
            if (!fitsSigned16OrUnsigned16(v.v)) {
                fail(what + " address " + std::to_string(static_cast<int32_t>(v.v)) + " doesn't fit in 16 bits");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
        emit8(static_cast<uint8_t>((v.v >> 8) & 0xFF));
    }

    // A 3-byte little-endian absolute-long address (bank in the third byte); freely crosses a
    // $xxFFFF/$xx+1 0000 bank boundary like any other 24-bit value - there is nothing special
    // about that boundary at the encoding level, only at the hardware-mapping level this
    // dialect's codegen never crosses (see W65816Codegen.h).
    void emitAbsLong(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_ && v.relocatable()) {
                fail(what + " operand must be a constant 24-bit address - absolute-long relocation isn't "
                            "supported by this backend's linker");
            }
            if (!fitsSigned24OrUnsigned24(v.v)) {
                fail(what + " address " + std::to_string(static_cast<int32_t>(v.v)) + " doesn't fit in 24 bits");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
        emit8(static_cast<uint8_t>((v.v >> 8) & 0xFF));
        emit8(static_cast<uint8_t>((v.v >> 16) & 0xFF));
    }

    // A 1-byte direct-page address: a constant 0-255 (the fixed pseudo-registers are equates).
    void emitDp(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_ && v.relocatable()) {
                fail(what + " operand must be a constant direct-page address, not a relocatable one");
            }
            if (v.v > 0xFF) {
                fail(what + " operand " + std::to_string(static_cast<int32_t>(v.v)) +
                     " isn't a direct-page address (0-255)");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
    }

    // The low or high byte of a 16-bit value - used by dblo/dbhi and by `<op>i`'s relocatable
    // case (see emitImm() below). A relocatable value is relocated by name against its label;
    // the high byte of a relocatable address plus a nonzero offset can't be patched exactly (the
    // low byte's carry into it isn't known), so that's an error - same as M65C02Assembler.cpp.
    void emitImm16(const Expr &e, bool high, const std::string &what) {
        Val v = eval(e);
        uint32_t value = v.v;
        if (stage_ == 2) {
            if (allowExternal_ && v.relocatable()) {
                checkRelocatable(v);
                if (!v.externalCount && v.localName.empty()) fail(what + ": '$' can't be relocated here");
                std::string name = v.externalCount ? v.external : v.localName;
                uint32_t addend = v.externalCount ? v.v : v.v - labels_.at(v.localName);
                if (high && (addend & 0xFF) != 0) {
                    fail(what + ": the high byte of a relocatable address plus an offset can't be patched exactly - "
                                "use a label at the wanted address");
                }
                relocations_.push_back({offset_, name, high ? kW65816RelocAbsHi8 : kW65816RelocAbsLo8});
                value = addend;
            } else if (!fitsSigned16OrUnsigned16(v.v)) {
                fail(what + " value " + std::to_string(static_cast<int32_t>(v.v)) +
                     " doesn't fit in 16 bits (-32768..65535)");
            }
        }
        emit8(static_cast<uint8_t>(high ? (value >> 8) & 0xFF : value & 0xFF));
    }

    // This backend's default 16-bit immediate: both bytes of a relocatable address can be
    // emitted in one instruction (unlike the 65C02 dialect's split `i`/`i_hi` convention), since
    // the 65816 itself encodes a 16-bit immediate as one 2-byte field.
    void emitImm(const Expr &e, bool wide, const std::string &what) {
        if (!wide) {
            Val v = eval(e);
            if (stage_ == 2 && allowExternal_ && v.relocatable()) {
                fail(what + " operand must be a constant 8-bit immediate, not a relocatable address");
            }
            emit8(checkedByte(v.v, what));
            return;
        }
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_ && v.relocatable()) {
                checkRelocatable(v);
                if (!v.externalCount && v.localName.empty()) fail(what + ": '$' can't be relocated here");
                std::string name = v.externalCount ? v.external : v.localName;
                uint32_t addend = v.externalCount ? v.v : v.v - labels_.at(v.localName);
                relocations_.push_back({offset_, name, kW65816RelocAbs16});
                emit8(static_cast<uint8_t>(addend & 0xFF));
                emit8(static_cast<uint8_t>((addend >> 8) & 0xFF));
                return;
            }
            if (!fitsSigned16OrUnsigned16(v.v)) {
                fail(what + " value " + std::to_string(static_cast<int32_t>(v.v)) +
                     " doesn't fit in 16 bits (-32768..65535)");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
        emit8(static_cast<uint8_t>((v.v >> 8) & 0xFF));
    }

    // A branch's signed 8-bit displacement, relative to the address after this 1-byte field.
    void emitBranch8(const Expr &target, const std::string &what) {
        uint32_t endAddr = orgBase_ + offset_ + 1;
        Val v = eval(target);
        if (stage_ == 2) {
            if (allowExternal_ && (v.externalCount != 0 || v.localNet != 1)) {
                fail(what + " target must be a label in this same object");
            }
            int32_t rel = static_cast<int32_t>(v.v) - static_cast<int32_t>(endAddr);
            if (rel < -128 || rel > 127) {
                fail(what + " target out of range (" + std::to_string(rel) + " bytes; a branch reaches -128..127)");
            }
            emit8(static_cast<uint8_t>(static_cast<int8_t>(rel)));
            return;
        }
        emit8(0);
    }

    // BRL/PER's signed 16-bit displacement, relative to the address after this 2-byte field.
    void emitBranch16(const Expr &target, const std::string &what) {
        uint32_t endAddr = orgBase_ + offset_ + 2;
        Val v = eval(target);
        if (stage_ == 2) {
            if (allowExternal_ && (v.externalCount != 0 || v.localNet != 1)) {
                fail(what + " target must be a label in this same object");
            }
            int32_t rel = static_cast<int32_t>(v.v) - static_cast<int32_t>(endAddr);
            if (rel < -32768 || rel > 32767) {
                fail(what + " target out of range (" + std::to_string(rel) +
                     " bytes; brl/per reach -32768..32767)");
            }
            uint16_t u = static_cast<uint16_t>(rel);
            emit8(static_cast<uint8_t>(u & 0xFF));
            emit8(static_cast<uint8_t>((u >> 8) & 0xFF));
            return;
        }
        emit8(0);
        emit8(0);
    }

    // The operand shapes this dialect accepts: a bare value (optionally indexed by x/y/s), a
    // paren group (optionally indexed by y afterward), or a bracket group (ditto). `inner`
    // receives the address expression; for jmp/jsr/jml the paren/bracket forms are absolute
    // (2-byte) rather than direct-page (1-byte) - see the `wide` bool below.
    Mode classify(const Mnemonic &mn, const std::vector<Operand> &ops, Expr &inner) {
        const std::string &m = mn.base;
        bool wideIndirect = (m == "jmp" || m == "jsr" || m == "jml");
        if (ops.empty()) return opcodeTable().at(m)[Acc] >= 0 ? Acc : Imp;
        if (ops.size() == 1 && ops[0].shape == OperandShape::Bare && isRegister(ops[0].expr, "a")) return Acc;
        if (ops.size() > 2) fail("'" + m + "' takes at most two operands");
        if (ops[0].shape == OperandShape::Bare &&
            (isRegister(ops[0].expr, "x") || isRegister(ops[0].expr, "y") || isRegister(ops[0].expr, "s"))) {
            fail("register '" + ops[0].expr[0].text + "' can't be the first operand");
        }

        if (ops.size() == 1 && ops[0].shape == OperandShape::Paren) {
            const Expr &g = ops[0].expr;
            if (g.size() >= 2 && g.back().sign == '+' && g.back().kind == SylKind::Symbol) {
                std::string last = toLower(g.back().text);
                if (last == "x") {
                    inner.assign(g.begin(), g.end() - 1);
                    return wideIndirect ? AbsIndX : DpIndX;
                }
                if (last == "s") {
                    fail("'(d+s)' needs a trailing ', y' - stack-relative-indirect is always indexed by y");
                }
            }
            inner = g;
            return wideIndirect ? AbsInd : DpInd;
        }
        if (ops.size() == 1 && ops[0].shape == OperandShape::Bracket) {
            inner = ops[0].expr;
            return wideIndirect ? AbsIndLong : DpIndLong;
        }
        if (ops.size() == 2) {
            if (ops[1].shape != OperandShape::Bare) fail("'" + m + "'s second operand must be a bare register");
            const Expr &idx = ops[1].expr;
            bool x = isRegister(idx, "x"), y = isRegister(idx, "y"), s = isRegister(idx, "s");
            if (!x && !y && !s) fail("'" + m + "'s second operand must be x, y or s");
            if (ops[0].shape == OperandShape::Paren) {
                if (!y) fail("'(...)'s trailing index must be y");
                const Expr &g = ops[0].expr;
                if (g.size() >= 2 && g.back().sign == '+' && g.back().kind == SylKind::Symbol &&
                    toLower(g.back().text) == "s") {
                    inner.assign(g.begin(), g.end() - 1);
                    return StackRelIndY;
                }
                inner = g;
                return DpIndY;
            }
            if (ops[0].shape == OperandShape::Bracket) {
                if (!y) fail("'[...]'s trailing index must be y");
                inner = ops[0].expr;
                return DpIndLongY;
            }
            // Bare, indexed.
            inner = ops[0].expr;
            if (s) {
                if (x || y) fail("internal: unreachable index combination");
                return StackRel;
            }
            return x ? AbsX : AbsY;
        }
        inner = ops[0].expr;
        return Abs;
    }

    // REP/SEP: exactly one bare 8-bit operand, their only mode.
    void encodeRepSep(const OpcodeRow &codes, const std::vector<Operand> &ops, const std::string &what) {
        if (ops.size() != 1 || ops[0].shape != OperandShape::Bare) fail(what + " needs exactly one operand");
        emit8(static_cast<uint8_t>(codes[Imm8]));
        emitImm(ops[0].expr, /*wide=*/false, what);
    }

    // MVN/MVP: two bare literal bank-byte operands (destination bank, source bank), encoded in
    // that same order right after the opcode.
    void encodeBlockMove(int opcode, const std::vector<Operand> &ops, const std::string &what) {
        if (ops.size() != 2 || ops[0].shape != OperandShape::Bare || ops[1].shape != OperandShape::Bare) {
            fail(what + " needs exactly two operands: destination bank, source bank");
        }
        emit8(static_cast<uint8_t>(opcode));
        emit8(checkedByte(constant(ops[0].expr, what + " destination bank"), what + " destination bank"));
        emit8(checkedByte(constant(ops[1].expr, what + " source bank"), what + " source bank"));
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Operand> &ops) {
        Mnemonic mn = splitMnemonic(mnemonic);
        const OpcodeRow &codes = opcodeTable().at(mn.base);
        const std::string what = "'" + mnemonic + "'";

        if (mn.base == "rep" || mn.base == "sep") {
            encodeRepSep(codes, ops, what);
            return;
        }
        if (mn.base == "mvn" || mn.base == "mvp") {
            encodeBlockMove(codes[Imp], ops, what);
            return;
        }
        // BRK/COP/WDM's optional trailing literal signature byte.
        if ((mn.base == "brk" || mn.base == "cop" || mn.base == "wdm") && ops.size() <= 1) {
            emit8(static_cast<uint8_t>(codes[Imp]));
            if (ops.size() == 1) {
                if (ops[0].shape != OperandShape::Bare) fail(what + " signature byte must be a bare value");
                emit8(checkedByte(constant(ops[0].expr, what + " signature byte"), what + " signature byte"));
            } else {
                emit8(0);
            }
            return;
        }

        Expr inner;
        Mode mode;
        if (mn.imm16 || mn.imm8) {
            if (ops.size() != 1 || ops[0].shape != OperandShape::Bare) fail(what + " needs exactly one operand");
            inner = ops[0].expr;
            mode = mn.imm8 ? Imm8 : Imm16;
        } else {
            mode = classify(mn, ops, inner);
            if (codes[Rel8] >= 0) {
                if (ops.size() != 1 || ops[0].shape != OperandShape::Bare) fail(what + " needs exactly one branch-target operand");
                mode = Rel8;
            } else if (codes[Rel16] >= 0) {
                if (ops.size() != 1 || ops[0].shape != OperandShape::Bare) fail(what + " needs exactly one target operand");
                mode = Rel16;
            }
            if (mn.directPage) {
                if (mode == Abs) mode = Dp;
                else if (mode == AbsX) mode = DpX;
                else if (mode == AbsY) mode = DpY;
                else fail("'.z' only applies to direct-page direct and indexed operands");
            }
            if (mn.absLong) {
                if (mode == Abs) mode = AbsLong;
                else if (mode == AbsX) mode = AbsLongX;
                else fail("'.l' only applies to a plain or X-indexed absolute operand");
            }
            // jml/jsl have no "near" (16-bit) form at all - only ever long - so a bare operand
            // needs no explicit `.l` the way a data instruction's does (it would be ambiguous
            // there, since most data instructions have both forms).
            if (mode == Abs && codes[Abs] < 0 && codes[AbsLong] >= 0) mode = AbsLong;
        }

        int opcode = codes[mode];
        if (opcode < 0) {
            if (mode == Imp) fail(what + " needs an operand");
            if (codes[Imp] >= 0) fail(what + " takes no operand");
            fail(what + " has no " + std::string(modeName(mode)) + " addressing mode");
        }
        emit8(static_cast<uint8_t>(opcode));
        switch (mode) {
            case Imp:
            case Acc:
                return;
            case Imm8:
                emitImm(inner, /*wide=*/false, what);
                return;
            case Imm16:
                emitImm(inner, /*wide=*/true, what);
                return;
            case Dp:
            case DpX:
            case DpY:
            case DpInd:
            case DpIndX:
            case DpIndY:
            case DpIndLong:
            case DpIndLongY:
            case StackRel:
            case StackRelIndY:
                emitDp(inner, what);
                return;
            case Abs:
            case AbsX:
            case AbsY:
            case AbsInd:
            case AbsIndX:
            case AbsIndLong:
                emitAbs16(inner, what);
                return;
            case AbsLong:
            case AbsLongX:
                emitAbsLong(inner, what);
                return;
            case Rel8:
                emitBranch8(inner, what);
                return;
            case Rel16:
                emitBranch16(inner, what);
                return;
            case kModeCount:
                break;
        }
        fail("internal: unhandled addressing mode");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_set<std::string> equates_;
    std::unordered_set<std::string> definedThisPass_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    std::unordered_set<std::string> ramLabels_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    uint32_t ramBase_ = 0;
    uint32_t ramCursor_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kW65816CoffMachine;
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());
    obj.dataSize = a.ramSize();

    for (const auto &kv : a.labels()) {
        if (a.isRamLabel(kv.first)) {
            obj.symbols.push_back({kv.first, kv.second, /*isDefined=*/true, /*isData=*/true});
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.type});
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

std::string assembleW65816(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleW65816DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleW65816Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
