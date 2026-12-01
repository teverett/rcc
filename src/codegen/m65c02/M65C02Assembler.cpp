#include "M65C02Assembler.h"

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

// `msg` without the "M65C02Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("M65C02Assembler: " + m), msg(m) {}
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

bool isRegisterName(const std::string &name) {
    std::string n = toLower(name);
    return n == "a" || n == "x" || n == "y";
}

// True when `e` is exactly the unsigned register name `reg`.
bool isRegister(const Expr &e, const char *reg) {
    return e.size() == 1 && e[0].sign == 0 && e[0].kind == SylKind::Symbol && toLower(e[0].text) == reg;
}

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, DbLo, DbHi, Times, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::vector<Expr> exprList;  // Equate (1)/Org (1)/Db/DbLo/DbHi (N)/Times' db value (0 or 1)
    std::string mnemonic;
    std::vector<Expr> operands;
    Expr timesCount;
    int srcLine = 0;   // C source line inside an asm block, else 0
    std::string text;  // the statement's own text, for error messages
};

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    if (srcLine <= 0) return text.empty() ? msg : msg + " in '" + text + "'";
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

Expr buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) {
        fail("bracketed operands aren't part of this target's dialect - indirect addressing is written with "
             "parentheses, e.g. '(zp), y'");
    }
    return exprToSyllables(ctx->expr());
}

Line buildLine(RccAsmParser::LineContext *ctx, antlr4::ANTLRInputStream &input) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());

    auto *stmt = ctx->statement();
    if (stmt == nullptr) return line;
    line.text = input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(), stmt->getStop()->getStopIndex()));
    // A compile-time symbol=value binding, independent of the location counter (the fixed
    // zero-page pseudo-registers).
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        line.exprList.push_back(exprToSyllables(assign->rhs));
        return line;
    }
    // `times (addr-($-$$)) db 0`: '@' placement padding (M65C02Codegen.cpp's emitPlacement()).
    if (auto *times = dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        line.kind = Line::Times;
        line.timesCount = exprToSyllables(times->count);
        if (toLower(times->mnemonic->getText()) != "db") fail("'times' only supports a 'db' body in this dialect");
        if (times->operand().size() > 1) fail("'times ... db' takes at most one value");
        for (auto *op : times->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().size() != 1) fail("'org' needs one address operand");
        line.exprList.push_back(buildOperand(instr->operand(0)));
        return line;
    }
    // db: plain byte values; dblo/dbhi: the low/high byte of a 16-bit expression (e.g. a
    // label's address).
    if (mnemonic == "db" || mnemonic == "dblo" || mnemonic == "dbhi") {
        line.kind = mnemonic == "db" ? Line::Db : mnemonic == "dblo" ? Line::DbLo : Line::DbHi;
        if (instr->operand().empty()) fail("'" + mnemonic + "' needs at least one value");
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address, N)
    // for the debug map.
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

// --- The W65C02S instruction set ------------------------------------------------

enum Mode {
    Imp,      // implied
    Acc,      // accumulator: `asl` or `asl a`
    Imm,      // immediate: `ldai v` (low byte of v) / `ldai_hi v` (high byte)
    Zp,       // `lda.z zp`
    ZpX,      // `lda.z zp, x`
    ZpY,      // `ldx.z zp, y`
    Abs,      // `lda addr`
    AbsX,     // `lda addr, x`
    AbsY,     // `lda addr, y`
    ZpInd,    // `lda (zp)`
    ZpIndX,   // `lda (zp+x)`: (zp,X)
    ZpIndY,   // `lda (zp), y`: (zp),Y
    AbsInd,   // `jmp (addr)`
    AbsIndX,  // `jmp (addr+x)`: (addr,X)
    Rel,      // branch: `beq label`
    ZpRel,    // `bbr0 zp, label`
    kModeCount
};

const char *modeName(Mode m) {
    switch (m) {
        case Imp: return "implied";
        case Acc: return "accumulator";
        case Imm: return "immediate";
        case Zp: return "zero-page";
        case ZpX: return "zero-page,X";
        case ZpY: return "zero-page,Y";
        case Abs: return "absolute";
        case AbsX: return "absolute,X";
        case AbsY: return "absolute,Y";
        case ZpInd: return "(zero-page)";
        case ZpIndX: return "(zero-page,X)";
        case ZpIndY: return "(zero-page),Y";
        case AbsInd: return "(absolute)";
        case AbsIndX: return "(absolute,X)";
        case Rel: return "relative";
        case ZpRel: return "zero-page,relative";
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
        // The eight cc=01 ALU/load/store instructions share one addressing-mode layout:
        // opcode = aaa<<5 | mode bits, plus the 65C02's (zp) form at aaa<<5 | 0x12.
        const std::pair<const char *, int> alu[] = {{"ora", 0x00}, {"and", 0x20}, {"eor", 0x40}, {"adc", 0x60},
                                                    {"sta", 0x80}, {"lda", 0xA0}, {"cmp", 0xC0}, {"sbc", 0xE0}};
        for (const auto &[name, base] : alu) {
            t[name] = row({{ZpIndX, base | 0x01}, {Zp, base | 0x05}, {Imm, base | 0x09}, {Abs, base | 0x0D},
                           {ZpIndY, base | 0x11}, {ZpInd, base | 0x12}, {ZpX, base | 0x15}, {AbsY, base | 0x19},
                           {AbsX, base | 0x1D}});
        }
        t["sta"][Imm] = -1;  // 0x89 is BIT #imm
        const std::pair<const char *, int> shifts[] = {{"asl", 0x00}, {"rol", 0x20}, {"lsr", 0x40}, {"ror", 0x60}};
        for (const auto &[name, base] : shifts) {
            t[name] = row({{Zp, base | 0x06}, {Acc, base | 0x0A}, {Abs, base | 0x0E}, {ZpX, base | 0x16},
                           {AbsX, base | 0x1E}});
        }
        t["inc"] = row({{Acc, 0x1A}, {Zp, 0xE6}, {ZpX, 0xF6}, {Abs, 0xEE}, {AbsX, 0xFE}});
        t["dec"] = row({{Acc, 0x3A}, {Zp, 0xC6}, {ZpX, 0xD6}, {Abs, 0xCE}, {AbsX, 0xDE}});
        t["ldx"] = row({{Imm, 0xA2}, {Zp, 0xA6}, {ZpY, 0xB6}, {Abs, 0xAE}, {AbsY, 0xBE}});
        t["ldy"] = row({{Imm, 0xA0}, {Zp, 0xA4}, {ZpX, 0xB4}, {Abs, 0xAC}, {AbsX, 0xBC}});
        t["stx"] = row({{Zp, 0x86}, {ZpY, 0x96}, {Abs, 0x8E}});
        t["sty"] = row({{Zp, 0x84}, {ZpX, 0x94}, {Abs, 0x8C}});
        t["stz"] = row({{Zp, 0x64}, {ZpX, 0x74}, {Abs, 0x9C}, {AbsX, 0x9E}});
        t["cpx"] = row({{Imm, 0xE0}, {Zp, 0xE4}, {Abs, 0xEC}});
        t["cpy"] = row({{Imm, 0xC0}, {Zp, 0xC4}, {Abs, 0xCC}});
        t["bit"] = row({{Imm, 0x89}, {Zp, 0x24}, {ZpX, 0x34}, {Abs, 0x2C}, {AbsX, 0x3C}});
        t["tsb"] = row({{Zp, 0x04}, {Abs, 0x0C}});
        t["trb"] = row({{Zp, 0x14}, {Abs, 0x1C}});
        t["jmp"] = row({{Abs, 0x4C}, {AbsInd, 0x6C}, {AbsIndX, 0x7C}});
        t["jsr"] = row({{Abs, 0x20}});
        const std::pair<const char *, int> branches[] = {{"bpl", 0x10}, {"bmi", 0x30}, {"bvc", 0x50},
                                                         {"bvs", 0x70}, {"bra", 0x80}, {"bcc", 0x90},
                                                         {"bcs", 0xB0}, {"bne", 0xD0}, {"beq", 0xF0}};
        for (const auto &[name, op] : branches) t[name] = row({{Rel, op}});
        const std::pair<const char *, int> implied[] = {
            {"brk", 0x00}, {"php", 0x08}, {"clc", 0x18}, {"plp", 0x28}, {"sec", 0x38}, {"rti", 0x40},
            {"pha", 0x48}, {"cli", 0x58}, {"phy", 0x5A}, {"rts", 0x60}, {"pla", 0x68}, {"sei", 0x78},
            {"ply", 0x7A}, {"dey", 0x88}, {"txa", 0x8A}, {"tya", 0x98}, {"txs", 0x9A}, {"tay", 0xA8},
            {"tax", 0xAA}, {"clv", 0xB8}, {"tsx", 0xBA}, {"iny", 0xC8}, {"dex", 0xCA}, {"wai", 0xCB},
            {"cld", 0xD8}, {"phx", 0xDA}, {"stp", 0xDB}, {"inx", 0xE8}, {"nop", 0xEA}, {"sed", 0xF8},
            {"plx", 0xFA}};
        for (const auto &[name, op] : implied) t[name] = row({{Imp, op}});
        for (int bit = 0; bit < 8; bit++) {
            std::string n = std::to_string(bit);
            t["rmb" + n] = row({{Zp, 0x07 + bit * 0x10}});
            t["smb" + n] = row({{Zp, 0x87 + bit * 0x10}});
            t["bbr" + n] = row({{ZpRel, 0x0F + bit * 0x10}});
            t["bbs" + n] = row({{ZpRel, 0x8F + bit * 0x10}});
        }
        return t;
    }();
    return table;
}

// The mnemonic's base instruction plus whatever its spelling forces: `.z` (zero page), `i`
// (immediate, low byte), `i_hi` (immediate, high byte), or one of the fixed-mode aliases.
struct Mnemonic {
    std::string base;
    bool zeroPage = false;
    bool immediate = false;
    bool immHigh = false;
    int aliasMode = -1;  // ldaind/staind (ZpIndY), jmpi (AbsInd), stzp (Zp)
};

Mnemonic splitMnemonic(const std::string &m) {
    const auto &table = opcodeTable();
    if (table.count(m)) return {m};
    static const std::unordered_map<std::string, std::pair<std::string, Mode>> aliases = {
        {"ldaind", {"lda", ZpIndY}}, {"staind", {"sta", ZpIndY}}, {"jmpi", {"jmp", AbsInd}}, {"stzp", {"stz", Zp}}};
    if (auto it = aliases.find(m); it != aliases.end()) {
        Mnemonic r{it->second.first};
        r.aliasMode = it->second.second;
        return r;
    }
    auto endsWith = [&](const std::string &suffix) {
        return m.size() > suffix.size() && m.compare(m.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    auto hasImm = [&](const std::string &base) {
        auto it = table.find(base);
        return it != table.end() && it->second[Imm] >= 0;
    };
    if (endsWith(".z")) {
        std::string base = m.substr(0, m.size() - 2);
        if (table.count(base)) {
            Mnemonic r{base};
            r.zeroPage = true;
            return r;
        }
    }
    if (endsWith("i_hi") && hasImm(m.substr(0, m.size() - 4))) {
        Mnemonic r{m.substr(0, m.size() - 4)};
        r.immediate = r.immHigh = true;
        return r;
    }
    if (endsWith("i") && hasImm(m.substr(0, m.size() - 1))) {
        Mnemonic r{m.substr(0, m.size() - 1)};
        r.immediate = true;
        return r;
    }
    for (const char *suffix : {"i_hi", "i"}) {
        std::string base = endsWith(suffix) ? m.substr(0, m.size() - std::string(suffix).size()) : "";
        if (table.count(base)) fail("'" + base + "' has no immediate addressing mode");
    }
    fail("unknown instruction '" + m + "'");
}

// --- Two-pass assembly ----------------------------------------------------------
//
// Every instruction's size is fixed by its spelling alone (mnemonic suffix and operand shape),
// never by an operand's value, so pass 1 and pass 2 run identical encoding logic.

struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t type;
};

// An evaluated expression: its value plus, in object mode, what it refers to. `localNet` counts
// this object's own label addresses (+1 added, -1 subtracted), so a label difference is a
// constant; `localName` is the last label added.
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
    // (address, source line) pairs from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        definedThisPass_.clear();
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

    void define(const std::string &name, uint32_t value) {
        if (isRegisterName(name)) fail("'" + name + "' is a register name and can't be defined as a symbol");
        if (!definedThisPass_.insert(name).second) fail("symbol '" + name + "' is defined more than once");
        labels_[name] = value;
    }

    // A label's value is the current location; an Equate's is its own expression's value.
    // `equates_` tracks the Equate names: they're constants, never relocated.
    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) define(lbl, orgBase_ + offset_);
        switch (line.kind) {
            case Line::None:
                return;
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
                for (const auto &e : line.exprList) emitImm(e, false, "'dblo'");
                return;
            case Line::DbHi:
                for (const auto &e : line.exprList) emitImm(e, true, "'dbhi'");
                return;
            case Line::Times: {
                uint32_t count = constant(line.timesCount, "'times' count");
                // A negative "times (addr-($-$$))" count wraps to a huge uint32_t: `addr` is
                // behind the current position already.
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

    // Object mode only: an expression a linker relocation can express exactly - at most one
    // label of this object or one external symbol, added (never subtracted), plus a constant.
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

    // A 2-byte little-endian absolute address.
    void emitAbs(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_) {
                checkRelocatable(v);
                if (v.localNet == 1) relocations_.push_back({offset_, "..", kM65C02RelocAbs16});
                if (v.externalCount == 1) relocations_.push_back({offset_, v.external, kM65C02RelocAbs16});
            }
            if (!fitsSigned16OrUnsigned16(v.v)) {
                fail(what + " address " + std::to_string(static_cast<int32_t>(v.v)) + " doesn't fit in 16 bits");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
        emit8(static_cast<uint8_t>((v.v >> 8) & 0xFF));
    }

    // A 1-byte zero-page address: a constant 0-255 (the fixed pseudo-registers are equates).
    void emitZp(const Expr &e, const std::string &what) {
        Val v = eval(e);
        if (stage_ == 2) {
            if (allowExternal_ && v.relocatable()) {
                fail(what + " operand must be a constant zero-page address, not a relocatable one");
            }
            if (v.v > 0xFF) {
                fail(what + " operand " + std::to_string(static_cast<int32_t>(v.v)) +
                     " isn't a zero-page address (0-255)");
            }
        }
        emit8(static_cast<uint8_t>(v.v & 0xFF));
    }

    // The low (`high` false) or high byte of a 16-bit value. A relocatable value is relocated by
    // name against its label, so the linker patches it from the label's fully resolved address.
    // The high byte of a relocatable address plus a nonzero offset can't be patched exactly (the
    // low byte's carry into it isn't known), so that's an error.
    void emitImm(const Expr &e, bool high, const std::string &what) {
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
                relocations_.push_back({offset_, name, high ? kM65C02RelocAbsHi8 : kM65C02RelocAbsLo8});
                value = addend;
            } else if (!fitsSigned16OrUnsigned16(v.v)) {
                fail(what + " value " + std::to_string(static_cast<int32_t>(v.v)) +
                     " doesn't fit in 16 bits (-32768..65535)");
            }
        }
        emit8(static_cast<uint8_t>(high ? (value >> 8) & 0xFF : value & 0xFF));
    }

    // A branch's signed 8-bit displacement, relative to the address after this 1-byte field (so
    // also correct for bbr/bbs, whose zero-page byte precedes it).
    void emitBranch(const Expr &target, const std::string &what) {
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

    // The operand shapes of the shared grammar: `v`, `v, x`, `v, y`, `(v)`, `(v+x)`, `(v), y`,
    // `a`, or none. `inner` receives the address expression.
    Mode classify(const Mnemonic &mn, const std::vector<Expr> &ops, Expr &inner) {
        const std::string &m = mn.base;
        auto isIndirect = [](const Expr &e) { return e.size() == 1 && e[0].sign == 0 && e[0].kind == SylKind::Group; };
        if (ops.empty()) return opcodeTable().at(m)[Acc] >= 0 ? Acc : Imp;
        if (ops.size() == 1 && isRegister(ops[0], "a")) return Acc;
        if (ops.size() > 2) fail("'" + m + "' takes at most two operands");
        if (isRegister(ops[0], "x") || isRegister(ops[0], "y")) {
            fail("register '" + ops[0][0].text + "' can't be the first operand");
        }
        if (ops.size() == 1 && isIndirect(ops[0])) {
            const Expr &g = ops[0][0].group;
            if (g.size() >= 2 && g.back().sign == '+' && g.back().kind == SylKind::Symbol && toLower(g.back().text) == "x") {
                inner.assign(g.begin(), g.end() - 1);
                return (m == "jmp" || m == "jsr") ? AbsIndX : ZpIndX;
            }
            inner = g;
            return (m == "jmp" || m == "jsr") ? AbsInd : ZpInd;
        }
        if (ops.size() == 2) {
            const Expr &idx = ops[1];
            bool x = isRegister(idx, "x"), y = isRegister(idx, "y");
            if (isIndirect(ops[0])) {
                if (y) {
                    inner = ops[0][0].group;
                    return ZpIndY;
                }
                if (x) fail("'(zp), x' isn't a 65C02 addressing mode - (zp,X) is written '(zp+x)'");
                fail("indirect operand '(...)' can only be indexed by y");
            }
            if (!x && !y) return ZpRel;  // bbr/bbs: zp, target
            inner = ops[0];
            return x ? AbsX : AbsY;
        }
        inner = ops[0];
        return Abs;
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<Expr> &ops) {
        Mnemonic mn = splitMnemonic(mnemonic);
        const OpcodeRow &codes = opcodeTable().at(mn.base);
        const std::string what = "'" + mnemonic + "'";

        // BRK's optional signature byte (the byte after it, skipped by the interrupt).
        if (mn.base == "brk" && !mn.zeroPage && ops.size() == 1) {
            emit8(0x00);
            emit8(checkedByte(constant(ops[0], "'brk' signature byte"), "'brk' signature byte"));
            return;
        }

        Expr inner;
        Mode mode;
        if (mn.immediate) {
            if (ops.size() != 1) fail(what + " needs exactly one operand");
            inner = ops[0];
            mode = Imm;
        } else if (mn.aliasMode >= 0) {
            if (ops.size() != 1) fail(what + " needs exactly one operand");
            inner = ops[0];
            mode = static_cast<Mode>(mn.aliasMode);
        } else {
            mode = classify(mn, ops, inner);
            if (codes[Rel] >= 0) {
                if (ops.size() != 1 || mode != Abs) fail(what + " needs exactly one branch-target operand");
                mode = Rel;
            } else if (codes[ZpRel] >= 0) {
                if (mode != ZpRel) fail(what + " needs a zero-page address and a branch target");
            } else if (mode == ZpRel) {
                fail(what + "'s second operand must be x or y");
            }
            if (mn.zeroPage) {
                if (mode == Abs) {
                    mode = Zp;
                } else if (mode == AbsX) {
                    mode = ZpX;
                } else if (mode == AbsY) {
                    mode = ZpY;
                } else {
                    fail("'.z' only applies to zero-page direct and indexed operands");
                }
            }
            // Zero-page-only instructions written without `.z` (rmb/smb).
            if (mode == Abs && codes[Abs] < 0 && codes[Zp] >= 0 && codes[Rel] < 0) mode = Zp;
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
            case Imm:
                emitImm(inner, mn.immHigh, what);
                return;
            case Zp:
            case ZpX:
            case ZpY:
            case ZpInd:
            case ZpIndX:
            case ZpIndY:
                emitZp(inner, what);
                return;
            case Abs:
            case AbsX:
            case AbsY:
            case AbsInd:
            case AbsIndX:
                emitAbs(inner, what);
                return;
            case Rel:
                emitBranch(inner, what);
                return;
            case ZpRel:
                emitZp(ops[0], what);
                emitBranch(ops[1], what);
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
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kM65C02CoffMachine;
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.type});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (the format Pdp7Assembler.h's assemblePdp7DebugMap()
// describes). `symbols` is the exact (label, isFunc) list the codegen collects.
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

std::string assembleM65C02(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleM65C02DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleM65C02Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
