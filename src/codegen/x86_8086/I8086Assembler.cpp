#include "I8086Assembler.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"
#include "fileformat/coff/CoffFormat.h"
#include "fileformat/elf/ElfFormat.h"

namespace rcc {

namespace {

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("I8086Assembler: " + msg); }

// Thrown while building or encoding one line; parseProgram()/Assembler::run() add the C
// source line and the statement's text before rethrowing it through fail().
struct AsmError {
    std::string msg;
};
[[noreturn]] void bad(const std::string &msg) { throw AsmError{msg}; }

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 -----------------------

// `Group` is a parenthesized sub-expression (`510-($-$$)`); its syllables evaluate
// recursively to one value, which the outer sign then adds or subtracts.
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;             // Number/Symbol
    std::vector<Syllable> group;  // Group
};

// Register numbers are the ModRM REG/RM encodings (Intel 8086 Family User's Manual, table
// 4-9); segment registers use the SR encoding (ES=0, CS=1, SS=2, DS=3).
struct Operand {
    enum Kind { Reg, SegReg, Mem, Imm, Far } kind = Imm;
    int reg = -1;
    int width = 0;  // Reg: 8 or 16. Mem: 0 (unspecified), 8, 16 or 32 (`far`/`dword`).
    // Mem: base is bx (3) or bp (5), index is si (6) or di (7); -1 when absent.
    int base = -1;
    int index = -1;
    int seg = -1;                // segment override, -1 for the default segment
    std::vector<Syllable> expr;  // Mem: displacement (may be empty). Imm: the value. Far: offset.
    std::vector<Syllable> farSeg;
    // Keywords written in front of an immediate/jump target.
    bool isShort = false, isNear = false, isFar = false, isStrict = false;
    int immSize = 0;  // `byte`/`word` in front of an immediate
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Bits, Org, Dw, Db, Times, Instr, DebugLine } kind = None;
    std::vector<Syllable> timesCount;
    std::string innerMnemonic;
    std::vector<std::vector<Syllable>> exprList;
    std::string mnemonic;
    std::vector<Operand> operands;
    int debugLine = 0;
    int srcLine = 0;   // C source line inside an asm block, else 0
    std::string text;  // the statement's own text, for error messages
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
    if (result.empty()) bad("empty expression");
    return result;
}

int reg16Index(const std::string &name) {
    static const std::unordered_map<std::string, int> regs = {
        {"ax", 0}, {"cx", 1}, {"dx", 2}, {"bx", 3}, {"sp", 4}, {"bp", 5}, {"si", 6}, {"di", 7},
    };
    auto it = regs.find(name);
    return it != regs.end() ? it->second : -1;
}

int reg8Index(const std::string &name) {
    static const std::unordered_map<std::string, int> regs = {
        {"al", 0}, {"cl", 1}, {"dl", 2}, {"bl", 3}, {"ah", 4}, {"ch", 5}, {"dh", 6}, {"bh", 7},
    };
    auto it = regs.find(name);
    return it != regs.end() ? it->second : -1;
}

int segRegIndex(const std::string &name) {
    static const std::unordered_map<std::string, int> regs = {{"es", 0}, {"cs", 1}, {"ss", 2}, {"ds", 3}};
    auto it = regs.find(name);
    return it != regs.end() ? it->second : -1;
}

// Register names the 80386 adds, rejected with a message that says so.
bool is386Register(const std::string &name) {
    static const std::set<std::string> regs = {"eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi",
                                               "fs",  "gs",  "cr0", "cr2", "cr3", "dr0", "dr7", "eip"};
    return regs.count(name) > 0;
}

bool isRegisterName(const std::string &name) {
    return reg16Index(name) >= 0 || reg8Index(name) >= 0 || segRegIndex(name) >= 0 || is386Register(name);
}

// Strips the leading `byte`/`word`/`short`/`near`/`far`/`strict` keywords from an
// immediate or jump-target expression into `op`.
void takeKeywords(std::vector<Syllable> &syls, Operand &op) {
    while (syls.size() > 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        std::string k = toLower(syls[0].text);
        if (k == "short") {
            op.isShort = true;
        } else if (k == "near") {
            op.isNear = true;
        } else if (k == "far") {
            op.isFar = true;
        } else if (k == "strict") {
            op.isStrict = true;
        } else if (k == "byte") {
            op.immSize = 8;
        } else if (k == "word") {
            op.immSize = 16;
        } else {
            break;
        }
        syls.erase(syls.begin());
    }
}

int sizeKeyword(const std::string &raw) {
    std::string k = toLower(raw);
    if (k == "byte") return 8;
    if (k == "word") return 16;
    if (k == "far" || k == "dword") return 32;
    bad("'" + raw + "' isn't an operand size (byte/word/far/dword)");
}

int segOverride(antlr4::Token *tok) {
    std::string name = toLower(tok->getText());
    int sr = segRegIndex(name);
    if (sr < 0) bad("'" + tok->getText() + "' isn't a segment register (es/cs/ss/ds)");
    return sr;
}

// `[...]`: any 8086 effective address - an optional base (bx/bp), an optional index
// (si/di) and an optional displacement, in any order, plus an optional segment override.
Operand buildMemory(RccAsmParser::OperandContext *ctx) {
    Operand op;
    op.kind = Operand::Mem;
    if (ctx->size) op.width = sizeKeyword(ctx->size->getText());
    if (ctx->segOuter && ctx->segInner) bad("two segment overrides on one memory operand");
    if (ctx->segOuter) op.seg = segOverride(ctx->segOuter);
    if (ctx->segInner) op.seg = segOverride(ctx->segInner);
    for (const Syllable &s : exprToSyllables(ctx->expr())) {
        std::string name = s.kind == SylKind::Symbol ? toLower(s.text) : std::string();
        if (s.kind == SylKind::Symbol && isRegisterName(name)) {
            if (s.sign == '-') bad("a register can't be subtracted in an effective address ('-" + s.text + "')");
            if (name == "bx" || name == "bp") {
                if (op.base >= 0) bad("an effective address has at most one base register (bx or bp)");
                op.base = reg16Index(name);
            } else if (name == "si" || name == "di") {
                if (op.index >= 0) bad("an effective address has at most one index register (si or di)");
                op.index = reg16Index(name);
            } else {
                bad("'" + s.text + "' can't address memory - only bx, bp, si and di can");
            }
            continue;
        }
        op.expr.push_back(s);
    }
    if (op.base < 0 && op.index < 0 && op.expr.empty()) bad("empty memory operand");
    return op;
}

Operand buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) return buildMemory(ctx);
    if (ctx->memRef()) bad("'*' memory operands aren't 8086 syntax");
    Operand op;
    if (ctx->pairHi) {
        if (ctx->size) {
            std::string k = toLower(ctx->size->getText());
            if (k != "far") bad("'" + ctx->size->getText() + "' can't qualify a far address");
        }
        op.kind = Operand::Far;
        op.farSeg = {{0, SylKind::Symbol, ctx->pairHi->getText(), {}}};
        op.expr = {{0, SylKind::Symbol, ctx->pairLo->getText(), {}}};
        if (isRegisterName(toLower(ctx->pairHi->getText()))) {
            bad("'" + ctx->pairHi->getText() + ":' is a segment override, which needs a bracketed memory operand ("
                + ctx->pairHi->getText() + ":[...])");
        }
        return op;
    }
    if (auto *far = ctx->farAddr()) {
        op.kind = Operand::Far;
        op.farSeg = exprToSyllables(far->seg);
        takeKeywords(op.farSeg, op);
        op.expr = exprToSyllables(far->off);
        return op;
    }
    auto syls = exprToSyllables(ctx->expr());
    takeKeywords(syls, op);
    if (syls.size() == 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol) {
        std::string name = toLower(syls[0].text);
        if (int r = reg16Index(name); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            op.width = 16;
            return op;
        }
        if (int r = reg8Index(name); r >= 0) {
            op.kind = Operand::Reg;
            op.reg = r;
            op.width = 8;
            return op;
        }
        if (int sr = segRegIndex(name); sr >= 0) {
            op.kind = Operand::SegReg;
            op.reg = sr;
            op.width = 16;
            return op;
        }
        if (is386Register(name)) bad("'" + syls[0].text + "' is an 80386 register, not available on the 8086/80286");
    }
    op.kind = Operand::Imm;
    op.expr = syls;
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
        if (src > 0) fail(withSourceLine(src, "", "syntax error: " + msg));
        fail(std::to_string(line) + ":" + std::to_string(col) + ": " + msg);
    }

   private:
    const std::vector<int> &srcLines_;
};

Line buildLine(RccAsmParser::LineContext *ctx) {
    Line line;
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());
    if (ctx->PARALLEL() || ctx->predicate()) bad("'||' and '[predicate]' prefixes aren't 8086 syntax");

    auto *stmt = ctx->statement();
    if (stmt == nullptr) return line;
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        bad("assignment statements aren't part of the 8086 dialect");
    }
    if (auto *times = dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        line.kind = Line::Times;
        line.timesCount = exprToSyllables(times->count);
        line.innerMnemonic = toLower(times->mnemonic->getText());
        for (auto *op : times->operand()) {
            if (op->LBRACKET() || !op->expr()) bad("'times' body operand must be a plain value");
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
        return line;
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) bad("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    auto plainOperands = [&](const char *what) {
        for (auto *op : instr->operand()) {
            if (!op->expr() || op->LBRACKET() || op->size) {
                bad(std::string("'") + what + "' operands must be plain values");
            }
            line.exprList.push_back(exprToSyllables(op->expr()));
        }
    };
    if (mnemonic == "bits") {
        line.kind = Line::Bits;
        if (instr->operand().size() != 1 || instr->operand(0)->getText() != "16") {
            bad("only 'BITS 16' is valid for the 8086/80286");
        }
        return line;
    }
    if (mnemonic == "org") {
        line.kind = Line::Org;
        plainOperands("org");
        if (line.exprList.size() != 1) bad("'org' needs exactly one address");
        return line;
    }
    if (mnemonic == "dw" || mnemonic == "db") {
        line.kind = mnemonic == "dw" ? Line::Dw : Line::Db;
        plainOperands(mnemonic.c_str());
        if (line.exprList.empty()) bad("'" + mnemonic + "' needs at least one value");
        return line;
    }
    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (address, N).
    if (mnemonic == "__line") {
        plainOperands("__line");
        if (line.exprList.size() != 1 || line.exprList[0].size() != 1 ||
            line.exprList[0][0].kind != SylKind::Number || line.exprList[0][0].sign != 0) {
            bad("'__line' takes exactly one bare non-negative number");
        }
        line.kind = Line::DebugLine;
        line.debugLine = std::stoi(line.exprList[0][0].text);
        line.exprList.clear();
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
        auto *instr = stmt ? dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt) : nullptr;
        if (instr && toLower(instr->mnemonic->getText()) == "__asmline") continue;
        std::string stmtText = stmt ? input.getText(antlr4::misc::Interval(stmt->getStart()->getStartIndex(),
                                                                           stmt->getStop()->getStopIndex()))
                                    : std::string();
        Line line;
        try {
            line = buildLine(lineCtx);
        } catch (const AsmError &e) {
            fail(withSourceLine(srcLine, stmtText, e.msg));
        }
        line.srcLine = srcLine;
        line.text = stmtText;
        lines.push_back(std::move(line));
    }
    return lines;
}

// A patch the linker still applies. Abs16 is an address field needing the symbol's final
// linked address added in; Rel16 is a jmp/call displacement needing `target - (site+2)`.
// (Values mirrored as kI8086RelocAbs16/Rel16 in I8086Assembler.h.)
enum class RelocKind : uint16_t { Abs16 = 1, Rel16 = 2 };
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    RelocKind kind;
};

// An evaluated expression. `localNet` counts this object's own addresses (labels, `$`,
// `$$`) added minus subtracted: 1 means the value moves with the object's load address (a
// relocation against ".."), 0 means it doesn't (a constant, or a difference of two
// addresses). `external` names the one undefined symbol it adds, if any.
struct Value {
    int64_t v = 0;
    int localNet = 0;
    std::string external;
    bool literal = true;  // made only of numbers
};

// --- Two-pass assembly ----------------------------------------------------
//
// Every pass runs the same encoding logic; only the last keeps the bytes. An instruction's
// size depends only on its text (a literal number's value counts, a symbol's never does),
// except a conditional jump, which starts short and becomes a reversed short jump around a
// near `jmp` when a pass finds its target out of range. Passes repeat until no jump grows.
class Assembler {
   public:
    Assembler(bool allowExternal, bool allow286) : allowExternal_(allowExternal), allow286_(allow286) {}

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        pass(lines);
        do {
            grew_ = false;
            checkRange_ = true;
            pass(lines);
        } while (grew_);
        stage_ = 2;
        pass(lines);
    }

    const std::vector<uint8_t> &bytes() const { return bytes_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    uint32_t orgBase() const { return orgBase_; }
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        debugLines_.clear();
        relocations_.clear();
        offset_ = 0;
        orgBase_ = 0;
        jccIndex_ = 0;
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
            case Line::Bits:
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
            case Line::Org: {
                Value v = eval(line.exprList.at(0));
                if (!v.external.empty()) bad("'org' needs a constant address");
                if (v.v < 0 || v.v > 0xFFFF) bad("'org' address out of the 16-bit range");
                orgBase_ = static_cast<uint32_t>(v.v);
                return;
            }
            case Line::Dw:
                for (const auto &e : line.exprList) emitWord(eval(e));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emitByte(eval(e), "'db' value");
                return;
            case Line::Times: {
                if (line.innerMnemonic != "db") bad("'times' only supports a 'db' body");
                Value count = eval(line.timesCount);
                if (count.v < 0 || count.v > 0x10000) {
                    bad("'times' count " + std::to_string(count.v) + " is negative or larger than 65536");
                }
                Value v = line.exprList.empty() ? Value{} : eval(line.exprList.at(0));
                for (int64_t i = 0; i < count.v; i++) emitByte(v, "'times' value");
                return;
            }
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
        }
    }

    // --- expression evaluation ---------

    int64_t parseNumber(const std::string &t) {
        try {
            if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
                return static_cast<int64_t>(std::stoull(t.substr(2), nullptr, 16));
            }
            return static_cast<int64_t>(std::stoull(t));
        } catch (const std::exception &) {
            bad("number '" + t + "' is too large");
        }
    }

    Value eval(const std::vector<Syllable> &syls) {
        Value total;
        for (const auto &syl : syls) {
            int sign = syl.sign == '-' ? -1 : 1;
            Value part;
            if (syl.kind == SylKind::Group) {
                part = eval(syl.group);
            } else if (syl.kind == SylKind::Number) {
                part.v = parseNumber(syl.text);
            } else {
                part.literal = false;
                if (syl.text == "$") {
                    part.v = orgBase_ + offset_;
                    part.localNet = 1;
                } else if (syl.text == "$$") {
                    part.v = orgBase_;
                    part.localNet = 1;
                } else if (auto it = labels_.find(syl.text); it != labels_.end()) {
                    part.v = it->second;
                    part.localNet = 1;
                } else if (stage_ == 2) {
                    if (isRegisterName(toLower(syl.text))) {
                        bad("register '" + syl.text + "' can't be used in an expression here");
                    }
                    if (!allowExternal_) bad("undefined symbol '" + syl.text + "'");
                    part.external = syl.text;
                }
            }
            if (!part.external.empty()) {
                if (sign < 0) bad("external symbol '" + part.external + "' can't be subtracted");
                if (!total.external.empty()) bad("an expression can name at most one external symbol");
                total.external = part.external;
            }
            total.v += sign * part.v;
            total.localNet += sign * part.localNet;
            total.literal = total.literal && part.literal;
        }
        return total;
    }

    // --- byte emission --------------------------------------------

    void emit8(uint8_t b) {
        bytes_.push_back(b);
        offset_ += 1;
    }
    void emit16(uint32_t v) {
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    void checkRelocatable(const Value &v) {
        if (!allowExternal_) return;
        if (v.localNet != 0 && v.localNet != 1) {
            bad("an expression can't add or subtract this object's own addresses unevenly");
        }
    }

    // A 16-bit field: the value must fit 16 bits (signed or unsigned), and in an object a
    // local address adds an Abs16 relocation against ".." and an external one against its
    // symbol.
    void emitWord(const Value &v, const char *what = "value") {
        if (stage_ == 2) {
            if (v.v < -32768 || v.v > 0xFFFF) {
                bad(std::string(what) + " " + std::to_string(v.v) + " doesn't fit in 16 bits");
            }
            checkRelocatable(v);
            if (allowExternal_ && v.localNet == 1) relocations_.push_back({offset_, "..", RelocKind::Abs16});
            if (!v.external.empty()) relocations_.push_back({offset_, v.external, RelocKind::Abs16});
        }
        emit16(static_cast<uint32_t>(v.v));
    }
    // An 8-bit field holds -128..255 and can't carry a relocation.
    void emitByte(const Value &v, const char *what = "value") {
        if (stage_ == 2) {
            if (!v.external.empty() || (allowExternal_ && v.localNet != 0)) {
                bad(std::string(what) + " can't be a relocatable address in an 8-bit field");
            }
            if (v.v < -128 || v.v > 0xFF) bad(std::string(what) + " " + std::to_string(v.v) + " doesn't fit in 8 bits");
        }
        emit8(static_cast<uint8_t>(v.v));
    }

    static bool fitsSigned8(int64_t v) {
        if (v >= -128 && v <= 127) return true;
        return v >= 0xFF80 && v <= 0xFFFF;  // the same 16-bit pattern as -128..-1
    }

    // --- ModRM ---------------------------------------------------

    // Segment override prefix for a memory operand (26/2E/36/3E).
    void emitSegPrefix(const Operand &op) {
        if (op.kind == Operand::Mem && op.seg >= 0) emit8(static_cast<uint8_t>(0x26 + op.seg * 8));
    }

    // Emits ModRM plus displacement for `rm` (register or memory) with `regField`. A
    // displacement written only with numbers uses the shortest form (none, 8-bit or 16-bit);
    // one naming a symbol is always 16 bits.
    void emitModRM(int regField, const Operand &rm) {
        if (rm.kind == Operand::Reg) {
            emit8(static_cast<uint8_t>(0xC0 | (regField << 3) | rm.reg));
            return;
        }
        if (rm.kind != Operand::Mem) bad("internal: ModRM operand is neither register nor memory");
        int code;
        if (rm.base == 3 && rm.index == 6) code = 0;
        else if (rm.base == 3 && rm.index == 7) code = 1;
        else if (rm.base == 5 && rm.index == 6) code = 2;
        else if (rm.base == 5 && rm.index == 7) code = 3;
        else if (rm.base < 0 && rm.index == 6) code = 4;
        else if (rm.base < 0 && rm.index == 7) code = 5;
        else if (rm.base == 5 && rm.index < 0) code = 6;
        else if (rm.base == 3 && rm.index < 0) code = 7;
        else code = -1;  // direct address
        uint8_t reg = static_cast<uint8_t>(regField << 3);
        if (code < 0) {
            emit8(static_cast<uint8_t>(0x06 | reg));
            emitWord(eval(rm.expr), "address");
            return;
        }
        if (rm.expr.empty()) {
            if (code == 6) {  // [bp] has no mod=00 form: it's [bp+0] with an 8-bit 0
                emit8(static_cast<uint8_t>(0x46 | reg));
                emit8(0);
                return;
            }
            emit8(static_cast<uint8_t>(code | reg));
            return;
        }
        Value d = eval(rm.expr);
        if (d.literal) {
            if (d.v == 0 && code != 6) {
                emit8(static_cast<uint8_t>(code | reg));
                return;
            }
            if (d.v >= -128 && d.v <= 127) {
                emit8(static_cast<uint8_t>(0x40 | code | reg));
                emit8(static_cast<uint8_t>(d.v));
                return;
            }
        }
        emit8(static_cast<uint8_t>(0x80 | code | reg));
        emitWord(d, "displacement");
    }

    void emitRM(std::initializer_list<uint8_t> opcode, int regField, const Operand &rm) {
        emitSegPrefix(rm);
        for (uint8_t b : opcode) emit8(b);
        emitModRM(regField, rm);
    }

    // --- operand checks ---------------------------------------------

    static bool isRM(const Operand &op) { return op.kind == Operand::Reg || op.kind == Operand::Mem; }
    static bool isAcc(const Operand &op) { return op.kind == Operand::Reg && op.reg == 0; }
    static bool isDirect(const Operand &op) { return op.kind == Operand::Mem && op.base < 0 && op.index < 0; }

    void require286(const std::string &what) {
        if (!allow286_) {
            bad("'" + what + "' is an 80286 instruction, not available for this target (use --target=i286)");
        }
    }

    void count(const std::string &m, const std::vector<Operand> &ops, size_t n) {
        if (ops.size() != n) {
            bad("'" + m + "' takes " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", not " +
                std::to_string(ops.size()));
        }
    }

    // The operand width (8 or 16) of a one- or two-operand instruction: from a register
    // operand, else the memory operand's size keyword, else the immediate's.
    int opWidth(const std::string &m, const Operand &a, const Operand *b = nullptr) {
        int w = 0;
        auto take = [&](const Operand &op) {
            int ow = 0;
            if (op.kind == Operand::Reg) ow = op.width;
            else if (op.kind == Operand::Mem) ow = op.width;
            else if (op.kind == Operand::Imm) ow = op.immSize;
            if (ow == 32) bad("'" + m + "' has no 32-bit (far/dword) form");
            if (ow == 0) return;
            if (w != 0 && w != ow) bad("'" + m + "' operand sizes don't match (8-bit and 16-bit)");
            w = ow;
        };
        take(a);
        if (b) take(*b);
        if (w == 0) bad("'" + m + "' needs an operand size: write 'byte' or 'word' before the memory operand");
        return w;
    }

    void emitImm(const Operand &op, int width, const char *what = "immediate") {
        Value v = eval(op.expr);
        if (width == 8) {
            emitByte(v, what);
        } else {
            emitWord(v, what);
        }
    }

    // Whether a word-sized immediate uses the sign-extended 8-bit form: a literal number
    // that fits, unless written `strict word`; `strict byte` demands it.
    bool useSignExtended8(const Operand &imm) {
        Value v = eval(imm.expr);
        if (imm.isStrict && imm.immSize == 16) return false;
        if (imm.isStrict && imm.immSize == 8) {
            if (!v.literal || !fitsSigned8(v.v)) bad("'strict byte' immediate must be a number in -128..127");
            return true;
        }
        return v.literal && fitsSigned8(v.v);
    }
    void emitSignExtended8(const Operand &imm) { emit8(static_cast<uint8_t>(eval(imm.expr).v)); }

    // --- jumps ---------------------------------------------------

    Value jumpTarget(const Operand &target, const std::string &m) {
        if (target.kind != Operand::Imm) bad("'" + m + "' needs a label or address");
        Value v = eval(target.expr);
        if (stage_ == 2 && allowExternal_ && v.external.empty() && v.localNet == 0) {
            bad("'" + m + "' to a fixed address can't be relocated - jump to a label instead");
        }
        return v;
    }

    // Near jmp/call: opcode + rel16, for any target in the 64 KB segment.
    void emitRel16(uint8_t opcode, const Operand &target, const std::string &m) {
        Value v = jumpTarget(target, m);
        uint32_t endAddr = orgBase_ + offset_ + 3;
        emit8(opcode);
        if (stage_ == 2 && !v.external.empty()) {
            relocations_.push_back({offset_, v.external, RelocKind::Rel16});
            emit16(static_cast<uint32_t>(v.v));
            return;
        }
        emit16(static_cast<uint32_t>(v.v - static_cast<int64_t>(endAddr)));
    }

    // A short (rel8) jump. `relaxable` (a conditional jump with no `short` keyword) turns into
    // the reversed condition skipping a near `jmp` once a pass finds the target out of
    // range; otherwise an out-of-range target is an error.
    void emitRel8(uint8_t opcode, const Operand &target, const std::string &m, bool relaxable) {
        size_t index = relaxable ? jccIndex_++ : 0;
        Value v = jumpTarget(target, m);
        if (stage_ == 2 && !v.external.empty()) {
            bad("'" + m + "' target '" + v.external + "' is in another file - a short jump can't reach it");
        }
        if (relaxable && longJcc_.count(index)) {
            emit8(static_cast<uint8_t>(opcode ^ 1));
            emit8(3);
            int64_t endAddr = orgBase_ + offset_ + 3;
            emit8(0xE9);
            emit16(static_cast<uint32_t>(v.v - endAddr));
            return;
        }
        int64_t rel = v.v - static_cast<int64_t>(orgBase_ + offset_ + 2);
        if (rel < -128 || rel > 127) {
            if (stage_ == 2) bad("'" + m + "' target is " + std::to_string(rel) + " bytes away, out of short (-128..127) range");
            if (relaxable && checkRange_) {
                longJcc_.insert(index);
                grew_ = true;
            }
        }
        emit8(opcode);
        emit8(static_cast<uint8_t>(static_cast<int8_t>(rel)));
    }

    // jmp far seg:off / call far seg:off - the segment must be a constant.
    void emitFarDirect(uint8_t opcode, const Operand &op) {
        Value seg = eval(op.farSeg);
        if (stage_ == 2 && (!seg.literal)) bad("a far address's segment must be a number");
        emit8(opcode);
        emitWord(eval(op.expr), "far offset");
        emitWord(seg, "far segment");
    }

    void encodeJmpCall(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 1);
        const Operand &t = ops[0];
        bool isCall = m == "call";
        if (t.kind == Operand::Far) {
            emitFarDirect(isCall ? 0x9A : 0xEA, t);
            return;
        }
        if (t.kind == Operand::Reg) {
            if (t.width != 16) bad("'" + m + "' through a register needs a 16-bit register");
            emitRM({0xFF}, isCall ? 2 : 4, t);
            return;
        }
        if (t.kind == Operand::Mem) {
            if (t.width == 32) {
                emitRM({0xFF}, isCall ? 3 : 5, t);
                return;
            }
            if (t.width == 8) bad("'" + m + "' through memory needs a word (near) or far pointer, not a byte");
            emitRM({0xFF}, isCall ? 2 : 4, t);
            return;
        }
        if (t.kind != Operand::Imm) bad("'" + m + "' needs a label, register or memory operand");
        if (t.isFar) bad("a far '" + m + "' needs a segment:offset address or a memory operand");
        if (t.isShort) {
            if (isCall) bad("'call' has no short form");
            emitRel8(0xEB, t, m, /*relaxable=*/false);
            return;
        }
        emitRel16(isCall ? 0xE8 : 0xE9, t, m);
    }

    // --- instruction groups --------------------------------------

    // ADD/OR/ADC/SBB/AND/SUB/XOR/CMP: op is the ModRM REG field (and opcode bits 5..3).
    void encodeAlu(const std::string &m, int op, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        const Operand &dst = ops[0];
        const Operand &src = ops[1];
        uint8_t base = static_cast<uint8_t>(op * 8);
        if (src.kind == Operand::Imm) {
            if (!isRM(dst)) bad("'" + m + "' destination must be a register or memory");
            int w = opWidth(m, dst, &src);
            if (isAcc(dst)) {
                if (w == 8) {
                    emit8(static_cast<uint8_t>(base + 4));
                    emitImm(src, 8);
                    return;
                }
                if (useSignExtended8(src)) {
                    emitRM({0x83}, op, dst);
                    emitSignExtended8(src);
                    return;
                }
                emit8(static_cast<uint8_t>(base + 5));
                emitImm(src, 16);
                return;
            }
            if (w == 8) {
                emitRM({0x80}, op, dst);
                emitImm(src, 8);
                return;
            }
            if (useSignExtended8(src)) {
                emitRM({0x83}, op, dst);
                emitSignExtended8(src);
                return;
            }
            emitRM({0x81}, op, dst);
            emitImm(src, 16);
            return;
        }
        if (src.kind == Operand::Reg && isRM(dst)) {
            int w = opWidth(m, dst, &src);
            emitRM({static_cast<uint8_t>(base + (w == 16 ? 1 : 0))}, src.reg, dst);
            return;
        }
        if (dst.kind == Operand::Reg && src.kind == Operand::Mem) {
            int w = opWidth(m, dst, &src);
            emitRM({static_cast<uint8_t>(base + (w == 16 ? 3 : 2))}, dst.reg, src);
            return;
        }
        bad("'" + m + "' has no form with these operands (memory to memory, or a segment register?)");
    }

    // NOT/NEG/MUL/IMUL/DIV/IDIV (F6/F7 group) and INC/DEC (FE/FF group).
    void encodeUnary(const std::string &m, uint8_t opcode8, int field, const std::vector<Operand> &ops) {
        count(m, ops, 1);
        if (!isRM(ops[0])) bad("'" + m + "' needs a register or memory operand");
        int w = opWidth(m, ops[0]);
        if ((m == "inc" || m == "dec") && ops[0].kind == Operand::Reg && w == 16) {
            emit8(static_cast<uint8_t>((m == "inc" ? 0x40 : 0x48) + ops[0].reg));
            return;
        }
        emitRM({static_cast<uint8_t>(opcode8 + (w == 16 ? 1 : 0))}, field, ops[0]);
    }

    void encodeShift(const std::string &m, int field, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        const Operand &dst = ops[0];
        const Operand &cnt = ops[1];
        if (!isRM(dst)) bad("'" + m + "' destination must be a register or memory");
        int w = opWidth(m, dst);
        uint8_t wbit = w == 16 ? 1 : 0;
        if (cnt.kind == Operand::Reg) {
            if (cnt.width != 8 || cnt.reg != 1) bad("'" + m + "' shift count register must be cl");
            emitRM({static_cast<uint8_t>(0xD2 + wbit)}, field, dst);
            return;
        }
        if (cnt.kind != Operand::Imm) bad("'" + m + "' count must be 1, cl or (80286) a number");
        Value v = eval(cnt.expr);
        if (v.literal && v.v == 1) {
            emitRM({static_cast<uint8_t>(0xD0 + wbit)}, field, dst);
            return;
        }
        require286(m + " by an immediate count other than 1");
        emitRM({static_cast<uint8_t>(0xC0 + wbit)}, field, dst);
        emitByte(v, "shift count");
    }

    void encodeMov(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        const Operand &dst = ops[0];
        const Operand &src = ops[1];
        if (dst.kind == Operand::SegReg) {
            if (dst.reg == 1) bad("'mov cs, ...' isn't a valid instruction - load cs with a far jmp or call");
            if (!isRM(src) || (src.kind == Operand::Reg && src.width != 16) || src.width == 8 || src.width == 32) {
                bad("'mov' into a segment register needs a 16-bit register or memory source");
            }
            emitRM({0x8E}, dst.reg, src);
            return;
        }
        if (src.kind == Operand::SegReg) {
            if (!isRM(dst) || (dst.kind == Operand::Reg && dst.width != 16) || dst.width == 8 || dst.width == 32) {
                bad("'mov' from a segment register needs a 16-bit register or memory destination");
            }
            emitRM({0x8C}, src.reg, dst);
            return;
        }
        if (src.kind == Operand::Imm) {
            int w = opWidth(m, dst, &src);
            if (dst.kind == Operand::Reg) {
                emit8(static_cast<uint8_t>((w == 16 ? 0xB8 : 0xB0) + dst.reg));
                emitImm(src, w);
                return;
            }
            if (dst.kind == Operand::Mem) {
                emitRM({static_cast<uint8_t>(w == 16 ? 0xC7 : 0xC6)}, 0, dst);
                emitImm(src, w);
                return;
            }
            bad("'mov' destination must be a register or memory");
        }
        if (dst.kind == Operand::Reg && src.kind == Operand::Reg) {
            int w = opWidth(m, dst, &src);
            emitRM({static_cast<uint8_t>(w == 16 ? 0x89 : 0x88)}, src.reg, dst);
            return;
        }
        if (dst.kind == Operand::Reg && src.kind == Operand::Mem) {
            int w = opWidth(m, dst, &src);
            if (isAcc(dst) && isDirect(src)) {
                emitSegPrefix(src);
                emit8(w == 16 ? 0xA1 : 0xA0);
                emitWord(eval(src.expr), "address");
                return;
            }
            emitRM({static_cast<uint8_t>(w == 16 ? 0x8B : 0x8A)}, dst.reg, src);
            return;
        }
        if (dst.kind == Operand::Mem && src.kind == Operand::Reg) {
            int w = opWidth(m, dst, &src);
            if (isAcc(src) && isDirect(dst)) {
                emitSegPrefix(dst);
                emit8(w == 16 ? 0xA3 : 0xA2);
                emitWord(eval(dst.expr), "address");
                return;
            }
            emitRM({static_cast<uint8_t>(w == 16 ? 0x89 : 0x88)}, src.reg, dst);
            return;
        }
        bad("'mov' has no form with these operands (memory to memory?)");
    }

    void encodePushPop(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 1);
        const Operand &op = ops[0];
        bool push = m == "push";
        if (op.kind == Operand::SegReg) {
            if (!push && op.reg == 1) bad("'pop cs' isn't a valid instruction");
            emit8(static_cast<uint8_t>((push ? 0x06 : 0x07) + op.reg * 8));
            return;
        }
        if (op.kind == Operand::Reg) {
            if (op.width != 16) bad("'" + m + "' needs a 16-bit register");
            emit8(static_cast<uint8_t>((push ? 0x50 : 0x58) + op.reg));
            return;
        }
        if (op.kind == Operand::Mem) {
            if (op.width == 8 || op.width == 32) bad("'" + m + "' of memory is word-sized only");
            if (push) {
                emitRM({0xFF}, 6, op);
            } else {
                emitRM({0x8F}, 0, op);
            }
            return;
        }
        if (op.kind == Operand::Imm && push) {
            require286("push imm");
            if (op.immSize == 8 && !op.isStrict) bad("'push' always pushes a word - use 'push strict byte' for the sign-extended form");
            if (useSignExtended8(op)) {
                emit8(0x6A);
                emitSignExtended8(op);
                return;
            }
            emit8(0x68);
            emitImm(op, 16);
            return;
        }
        bad("'" + m + "' needs a register, segment register or memory operand");
    }

    void encodeXchg(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        const Operand &a = ops[0];
        const Operand &b = ops[1];
        int w = opWidth(m, a, &b);
        if (a.kind == Operand::Reg && b.kind == Operand::Reg) {
            if (w == 16 && (isAcc(a) || isAcc(b))) {
                emit8(static_cast<uint8_t>(0x90 + (isAcc(a) ? b.reg : a.reg)));
                return;
            }
            emitRM({static_cast<uint8_t>(w == 16 ? 0x87 : 0x86)}, a.reg, b);
            return;
        }
        if (a.kind == Operand::Reg && b.kind == Operand::Mem) {
            emitRM({static_cast<uint8_t>(w == 16 ? 0x87 : 0x86)}, a.reg, b);
            return;
        }
        if (a.kind == Operand::Mem && b.kind == Operand::Reg) {
            emitRM({static_cast<uint8_t>(w == 16 ? 0x87 : 0x86)}, b.reg, a);
            return;
        }
        bad("'xchg' needs a register and a register or memory operand");
    }

    void encodeTest(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        const Operand &a = ops[0];
        const Operand &b = ops[1];
        int w = opWidth(m, a, &b);
        uint8_t wbit = w == 16 ? 1 : 0;
        if (b.kind == Operand::Imm) {
            if (!isRM(a)) bad("'test' needs a register or memory operand");
            if (isAcc(a)) {
                emit8(static_cast<uint8_t>(0xA8 + wbit));
            } else {
                emitRM({static_cast<uint8_t>(0xF6 + wbit)}, 0, a);
            }
            emitImm(b, w);
            return;
        }
        if (b.kind == Operand::Reg && isRM(a)) {
            emitRM({static_cast<uint8_t>(0x84 + wbit)}, b.reg, a);
            return;
        }
        if (a.kind == Operand::Reg && b.kind == Operand::Mem) {
            emitRM({static_cast<uint8_t>(0x84 + wbit)}, a.reg, b);
            return;
        }
        bad("'test' has no form with these operands");
    }

    void encodeInOut(const std::string &m, const std::vector<Operand> &ops) {
        count(m, ops, 2);
        bool in = m == "in";
        const Operand &acc = in ? ops[0] : ops[1];
        const Operand &port = in ? ops[1] : ops[0];
        if (!isAcc(acc)) bad("'" + m + "' transfers through al or ax only");
        uint8_t wbit = acc.width == 16 ? 1 : 0;
        if (port.kind == Operand::Reg && port.width == 16 && port.reg == 2) {
            emit8(static_cast<uint8_t>((in ? 0xEC : 0xEE) + wbit));
            return;
        }
        if (port.kind == Operand::Imm) {
            emit8(static_cast<uint8_t>((in ? 0xE4 : 0xE6) + wbit));
            Value v = eval(port.expr);
            if (stage_ == 2 && (v.v < 0 || v.v > 0xFF)) bad("port number " + std::to_string(v.v) + " isn't in 0..255 (use dx)");
            emitByte(v, "port number");
            return;
        }
        bad("'" + m + "' port must be a number 0..255 or dx");
    }

    // LEA/LDS/LES/BOUND/LAR/LSL: a 16-bit register and a memory (or for LAR/LSL also a
    // register) operand.
    void encodeRegMem(const std::string &m, std::initializer_list<uint8_t> opcode, const std::vector<Operand> &ops,
                      bool allowRegSource = false) {
        count(m, ops, 2);
        if (ops[0].kind != Operand::Reg || ops[0].width != 16) bad("'" + m + "' destination must be a 16-bit register");
        const Operand &src = ops[1];
        if (src.kind == Operand::Mem || (allowRegSource && src.kind == Operand::Reg && src.width == 16)) {
            emitRM(opcode, ops[0].reg, src);
            return;
        }
        bad(std::string("'") + m + "' source must be " + (allowRegSource ? "a 16-bit register or memory" : "memory"));
    }

    void encodeRM16Group(const std::string &m, uint8_t opcode2, int field, const std::vector<Operand> &ops,
                         bool memOnly) {
        count(m, ops, 1);
        const Operand &op = ops[0];
        if (memOnly) {
            if (op.kind != Operand::Mem) bad("'" + m + "' needs a memory operand");
        } else if (!(op.kind == Operand::Mem || (op.kind == Operand::Reg && op.width == 16))) {
            bad("'" + m + "' needs a 16-bit register or memory operand");
        }
        emitRM({0x0F, opcode2}, field, op);
    }

    void encodeImul286(const std::string &m, const std::vector<Operand> &ops) {
        require286("imul with an immediate");
        const Operand &dst = ops[0];
        const Operand &src = ops.size() == 3 ? ops[1] : ops[0];
        const Operand &imm = ops.back();
        if (dst.kind != Operand::Reg || dst.width != 16) bad("'imul' destination must be a 16-bit register");
        if (!(src.kind == Operand::Mem || (src.kind == Operand::Reg && src.width == 16))) {
            bad("'imul' source must be a 16-bit register or memory");
        }
        if (imm.kind != Operand::Imm) {
            bad("'" + m + "' with two register/memory operands is an 80386 instruction - the 80286 form multiplies by an immediate");
        }
        if (useSignExtended8(imm)) {
            emitRM({0x6B}, dst.reg, src);
            emitSignExtended8(imm);
            return;
        }
        emitRM({0x69}, dst.reg, src);
        emitImm(imm, 16);
    }

    void noOperands(const std::string &m, const std::vector<Operand> &ops) {
        if (!ops.empty()) bad("'" + m + "' takes no operands");
    }

    bool encodeSimple(const std::string &m, const std::vector<Operand> &ops) {
        static const std::unordered_map<std::string, uint8_t> one = {
            {"nop", 0x90},   {"hlt", 0xF4},   {"cli", 0xFA},   {"sti", 0xFB},   {"clc", 0xF8},
            {"stc", 0xF9},   {"cmc", 0xF5},   {"cld", 0xFC},   {"std", 0xFD},   {"cbw", 0x98},
            {"cwd", 0x99},   {"lahf", 0x9F},  {"sahf", 0x9E},  {"pushf", 0x9C}, {"popf", 0x9D},
            {"aaa", 0x37},   {"aas", 0x3F},   {"daa", 0x27},   {"das", 0x2F},   {"xlat", 0xD7},
            {"xlatb", 0xD7}, {"wait", 0x9B},  {"fwait", 0x9B}, {"int3", 0xCC},  {"into", 0xCE},
            {"iret", 0xCF},  {"movsb", 0xA4}, {"movsw", 0xA5}, {"cmpsb", 0xA6}, {"cmpsw", 0xA7},
            {"scasb", 0xAE}, {"scasw", 0xAF}, {"lodsb", 0xAC}, {"lodsw", 0xAD}, {"stosb", 0xAA},
            {"stosw", 0xAB},
        };
        static const std::unordered_map<std::string, uint8_t> one286 = {
            {"pusha", 0x60}, {"popa", 0x61}, {"leave", 0xC9}, {"insb", 0x6C},
            {"insw", 0x6D},  {"outsb", 0x6E}, {"outsw", 0x6F},
        };
        if (auto it = one.find(m); it != one.end()) {
            noOperands(m, ops);
            emit8(it->second);
            return true;
        }
        if (auto it = one286.find(m); it != one286.end()) {
            require286(m);
            noOperands(m, ops);
            emit8(it->second);
            return true;
        }
        if (m == "aam" || m == "aad") {
            noOperands(m, ops);
            emit8(m == "aam" ? 0xD4 : 0xD5);
            emit8(0x0A);
            return true;
        }
        if (m == "clts") {
            require286(m);
            noOperands(m, ops);
            emit8(0x0F);
            emit8(0x06);
            return true;
        }
        return false;
    }

    static bool isStringOp(const std::string &m) {
        static const std::set<std::string> ops = {"movsb", "movsw", "cmpsb", "cmpsw", "scasb", "scasw",
                                                  "lodsb", "lodsw", "stosb", "stosw", "insb",  "insw",
                                                  "outsb", "outsw"};
        return ops.count(m) > 0;
    }

    // rep/repe/repz/repne/repnz/lock and es/cs/ss/ds as prefix bytes: alone on a line (they
    // then apply to the next instruction), or a repeat prefix followed by a string mnemonic.
    bool encodePrefix(const std::string &m, const std::vector<Operand> &ops) {
        static const std::unordered_map<std::string, uint8_t> prefixes = {
            {"rep", 0xF3}, {"repe", 0xF3}, {"repz", 0xF3}, {"repne", 0xF2}, {"repnz", 0xF2},
            {"lock", 0xF0}, {"es", 0x26},  {"cs", 0x2E},   {"ss", 0x36},    {"ds", 0x3E},
        };
        auto it = prefixes.find(m);
        if (it == prefixes.end()) return false;
        if (ops.empty()) {
            emit8(it->second);
            return true;
        }
        bool repeat = m.compare(0, 3, "rep") == 0;
        if (repeat && ops.size() == 1 && ops[0].kind == Operand::Imm && ops[0].expr.size() == 1 &&
            ops[0].expr[0].kind == SylKind::Symbol && ops[0].expr[0].sign == 0) {
            std::string inner = toLower(ops[0].expr[0].text);
            if (!isStringOp(inner)) bad("'" + m + "' only repeats a string instruction, not '" + inner + "'");
            emit8(it->second);
            encodeSimple(inner, {});
            return true;
        }
        if (repeat) bad("'" + m + "' must be followed by a string instruction (movsb, stosw, ...)");
        bad("'" + m + "' is a prefix: write it alone on the line before the instruction it applies to");
    }

    void encodeInstr(const std::string &m, const std::vector<Operand> &ops) {
        if (encodeSimple(m, ops)) return;
        if (encodePrefix(m, ops)) return;

        static const std::unordered_map<std::string, int> alu = {
            {"add", 0}, {"or", 1}, {"adc", 2}, {"sbb", 3}, {"and", 4}, {"sub", 5}, {"xor", 6}, {"cmp", 7},
        };
        if (auto it = alu.find(m); it != alu.end()) return encodeAlu(m, it->second, ops);

        static const std::unordered_map<std::string, int> shifts = {
            {"rol", 0}, {"ror", 1}, {"rcl", 2}, {"rcr", 3}, {"shl", 4}, {"sal", 4}, {"shr", 5}, {"sar", 7},
        };
        if (auto it = shifts.find(m); it != shifts.end()) return encodeShift(m, it->second, ops);

        static const std::unordered_map<std::string, int> f6 = {
            {"not", 2}, {"neg", 3}, {"mul", 4}, {"imul", 5}, {"div", 6}, {"idiv", 7},
        };
        if (m == "imul" && ops.size() >= 2) {
            if (ops.size() > 3) count(m, ops, 3);
            return encodeImul286(m, ops);
        }
        if (auto it = f6.find(m); it != f6.end()) return encodeUnary(m, 0xF6, it->second, ops);
        if (m == "inc") return encodeUnary(m, 0xFE, 0, ops);
        if (m == "dec") return encodeUnary(m, 0xFE, 1, ops);

        if (m == "mov") return encodeMov(m, ops);
        // "movb ax, [mem]" / "movb [mem], ax": this dialect's older spelling of
        // "mov al, [mem]" / "mov [mem], al".
        if (m == "movb") {
            count(m, ops, 2);
            if (ops[0].kind == Operand::Reg && ops[0].width == 16 && ops[0].reg == 0 && ops[1].kind == Operand::Mem) {
                emitRM({0x8A}, 0, ops[1]);
                return;
            }
            if (ops[1].kind == Operand::Reg && ops[1].width == 16 && ops[1].reg == 0 && ops[0].kind == Operand::Mem) {
                emitRM({0x88}, 0, ops[0]);
                return;
            }
            bad("'movb' only moves between ax's low byte and memory (write 'mov al, ...' instead)");
        }
        if (m == "push" || m == "pop") return encodePushPop(m, ops);
        // "pushb imm8": this dialect's spelling of the 80286's sign-extended `push` (6A ib).
        if (m == "pushb") {
            require286("pushb");
            count(m, ops, 1);
            if (ops[0].kind != Operand::Imm) bad("'pushb' needs an immediate operand");
            emit8(0x6A);
            Value v = eval(ops[0].expr);
            if (stage_ == 2 && !fitsSigned8(v.v) && !(v.v >= 0 && v.v <= 0xFF)) {
                bad("'pushb' immediate " + std::to_string(v.v) + " doesn't fit in 8 bits");
            }
            v.v &= 0xFF;
            emitByte(v, "'pushb' immediate");
            return;
        }
        if (m == "xchg") return encodeXchg(m, ops);
        if (m == "test") return encodeTest(m, ops);
        if (m == "in" || m == "out") return encodeInOut(m, ops);
        if (m == "lea") return encodeRegMem(m, {0x8D}, ops);
        if (m == "lds" || m == "les") {
            if (ops.size() == 2 && ops[1].kind == Operand::Mem && ops[1].width != 0 && ops[1].width != 32) {
                bad("'" + m + "' loads a far pointer (dword), not a " + std::to_string(ops[1].width) + "-bit value");
            }
            return encodeRegMem(m, {static_cast<uint8_t>(m == "lds" ? 0xC5 : 0xC4)}, ops);
        }

        if (m == "jmp" || m == "call") return encodeJmpCall(m, ops);
        // "callf [mem]": this dialect's spelling of "call far [mem]".
        if (m == "callf") {
            count(m, ops, 1);
            if (ops[0].kind != Operand::Mem) bad("'callf' needs a memory operand holding a far pointer");
            emitRM({0xFF}, 3, ops[0]);
            return;
        }
        if (m == "ret" || m == "retn" || m == "retf") {
            bool far = m == "retf";
            if (ops.empty()) {
                emit8(far ? 0xCB : 0xC3);
                return;
            }
            count(m, ops, 1);
            if (ops[0].kind != Operand::Imm) bad("'" + m + "' takes an optional byte count to pop");
            emit8(far ? 0xCA : 0xC2);
            emitImm(ops[0], 16, "byte count");
            return;
        }
        if (m == "int") {
            count(m, ops, 1);
            if (ops[0].kind != Operand::Imm) bad("'int' needs an interrupt number 0..255");
            emit8(0xCD);
            Value v = eval(ops[0].expr);
            if (stage_ == 2 && (v.v < 0 || v.v > 0xFF)) bad("interrupt number " + std::to_string(v.v) + " isn't in 0..255");
            emitByte(v, "interrupt number");
            return;
        }

        static const std::unordered_map<std::string, uint8_t> jcc = {
            {"jo", 0x70},  {"jno", 0x71}, {"jb", 0x72},   {"jc", 0x72},  {"jnae", 0x72}, {"jae", 0x73},
            {"jnb", 0x73}, {"jnc", 0x73}, {"je", 0x74},   {"jz", 0x74},  {"jne", 0x75},  {"jnz", 0x75},
            {"jbe", 0x76}, {"jna", 0x76}, {"ja", 0x77},   {"jnbe", 0x77}, {"js", 0x78},  {"jns", 0x79},
            {"jp", 0x7A},  {"jpe", 0x7A}, {"jnp", 0x7B},  {"jpo", 0x7B}, {"jl", 0x7C},   {"jnge", 0x7C},
            {"jge", 0x7D}, {"jnl", 0x7D}, {"jle", 0x7E},  {"jng", 0x7E}, {"jg", 0x7F},   {"jnle", 0x7F},
        };
        if (auto it = jcc.find(m); it != jcc.end()) {
            count(m, ops, 1);
            if (ops[0].isNear) bad("a near conditional jump is an 80386 instruction - '" + m + "' is short only");
            if (ops[0].isFar) bad("'" + m + "' has no far form");
            emitRel8(it->second, ops[0], m, /*relaxable=*/!ops[0].isShort);
            return;
        }
        static const std::unordered_map<std::string, uint8_t> loops = {
            {"loop", 0xE2}, {"loope", 0xE1}, {"loopz", 0xE1}, {"loopne", 0xE0}, {"loopnz", 0xE0}, {"jcxz", 0xE3},
        };
        if (auto it = loops.find(m); it != loops.end()) {
            count(m, ops, 1);
            if (ops[0].isNear || ops[0].isFar) bad("'" + m + "' is short only");
            emitRel8(it->second, ops[0], m, /*relaxable=*/false);
            return;
        }

        // "esc opcode, r/m": hands an instruction to a coprocessor (the 8087). `opcode` is
        // six bits: the high three go in the D8..DF opcode, the low three in ModRM REG.
        if (m == "esc") {
            count(m, ops, 2);
            if (ops[0].kind != Operand::Imm || !isRM(ops[1])) bad("'esc' needs an opcode 0..63 and a register or memory operand");
            Value v = eval(ops[0].expr);
            if (!v.literal || v.v < 0 || v.v > 63) bad("'esc' opcode must be a number 0..63");
            emitRM({static_cast<uint8_t>(0xD8 + (v.v >> 3))}, static_cast<int>(v.v & 7), ops[1]);
            return;
        }

        // --- 80286 additions ---
        if (m == "bound") {
            require286(m);
            if (ops.size() == 2 && ops[1].kind == Operand::Mem && ops[1].width != 0 && ops[1].width != 32) {
                bad("'bound' reads a pair of words (dword) from memory");
            }
            return encodeRegMem(m, {0x62}, ops);
        }
        if (m == "enter") {
            require286(m);
            count(m, ops, 2);
            if (ops[0].kind != Operand::Imm || ops[1].kind != Operand::Imm) {
                bad("'enter' needs two immediate operands (frame size, nesting level)");
            }
            emit8(0xC8);
            emitImm(ops[0], 16, "frame size");
            Value level = eval(ops[1].expr);
            if (stage_ == 2 && (level.v < 0 || level.v > 31)) bad("'enter' nesting level must be 0..31");
            emitByte(level, "nesting level");
            return;
        }
        if (m == "arpl") {
            require286(m);
            count(m, ops, 2);
            if (ops[1].kind != Operand::Reg || ops[1].width != 16 ||
                !(ops[0].kind == Operand::Mem || (ops[0].kind == Operand::Reg && ops[0].width == 16))) {
                bad("'arpl' needs a 16-bit register/memory destination and a 16-bit register source");
            }
            emitRM({0x63}, ops[1].reg, ops[0]);
            return;
        }
        if (m == "lar" || m == "lsl") {
            require286(m);
            return encodeRegMem(m, {0x0F, static_cast<uint8_t>(m == "lar" ? 0x02 : 0x03)}, ops, /*allowRegSource=*/true);
        }
        static const std::unordered_map<std::string, int> table01 = {{"sgdt", 0}, {"sidt", 1}, {"lgdt", 2}, {"lidt", 3}};
        if (auto it = table01.find(m); it != table01.end()) {
            require286(m);
            return encodeRM16Group(m, 0x01, it->second, ops, /*memOnly=*/true);
        }
        static const std::unordered_map<std::string, int> table00 = {
            {"sldt", 0}, {"str", 1}, {"lldt", 2}, {"ltr", 3}, {"verr", 4}, {"verw", 5},
        };
        if (auto it = table00.find(m); it != table00.end()) {
            require286(m);
            return encodeRM16Group(m, 0x00, it->second, ops, /*memOnly=*/false);
        }
        if (m == "smsw" || m == "lmsw") {
            require286(m);
            return encodeRM16Group(m, 0x01, m == "smsw" ? 4 : 6, ops, /*memOnly=*/false);
        }

        unknownMnemonic(m);
    }

    [[noreturn]] static void unknownMnemonic(const std::string &m) {
        static const std::set<std::string> i386 = {
            "movzx", "movsx", "pushad", "popad", "pushfd", "popfd", "cdq", "cwde", "bt", "bts", "btr", "btc",
            "bsf", "bsr", "shld", "shrd", "jecxz", "lfs", "lgs", "lss", "iretd", "insd", "outsd", "movsd",
            "stosd", "lodsd", "scasd", "cmpsd", "bswap", "cmpxchg", "xadd", "cpuid", "rdtsc", "invd", "wbinvd",
            "invlpg", "seto", "setno", "setb", "setae", "sete", "setne", "setbe", "seta", "sets", "setns",
            "setp", "setnp", "setl", "setge", "setle", "setg", "sysenter", "cmov", "cmove", "cmovne",
        };
        if (i386.count(m)) bad("'" + m + "' is an 80386-or-later instruction, not available on the 8086/80286");
        if (m == "loadall") {
            bad("'loadall' is undocumented (not in the Intel 80286 Programmer's Reference Manual) and isn't supported");
        }
        static const std::set<std::string> x87 = {
            "fld",   "fst",   "fstp",  "fild",  "fist",  "fistp", "fbld",  "fbstp", "fxch",  "fadd",  "faddp",
            "fiadd", "fsub",  "fsubp", "fsubr", "fisub", "fmul",  "fmulp", "fimul", "fdiv",  "fdivp", "fdivr",
            "fidiv", "fcom",  "fcomp", "fcompp", "ficom", "ftst", "fxam",  "fsqrt", "fscale", "fprem", "frndint",
            "fxtract", "fabs", "fchs", "fptan", "fpatan", "f2xm1", "fyl2x", "fyl2xp1", "fldz", "fld1", "fldpi",
            "fldl2t", "fldl2e", "fldlg2", "fldln2", "finit", "fninit", "fclex", "fnclex", "fstsw", "fnstsw",
            "fstcw", "fnstcw", "fldcw", "fstenv", "fldenv", "fsave", "frstor", "fincstp", "fdecstp", "ffree",
            "fnop", "feni", "fdisi", "fsetpm",
        };
        if (x87.count(m)) {
            bad("'" + m + "' is an 8087/80287 coprocessor instruction; those aren't supported - use 'esc'");
        }
        bad("unsupported instruction '" + m + "'");
    }

    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    bool allowExternal_;
    bool allow286_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool checkRange_ = false;
    bool grew_ = false;
    size_t jccIndex_ = 0;
    std::set<size_t> longJcc_;
};

// The one `.text` section is `bytes()` as-is; each label's symbol value is its offset
// within that section (address minus orgBase()).
ObjectFile buildObjectFile(const Assembler &a, uint16_t machineType) {
    ObjectFile obj;
    obj.machineType = machineType;
    obj.base = a.orgBase();
    const auto &bytesVec = a.bytes();
    obj.textBytes.assign(bytesVec.begin(), bytesVec.end());

    for (const auto &kv : a.labels()) {
        obj.symbols.push_back({kv.first, kv.second - a.orgBase(), /*isDefined=*/true});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    // Every relocation's target symbol needs a symbol-table entry (the writer resolves
    // relocations by index) - add one, undefined, for any name not already a local label.
    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        obj.relocations.push_back({r.byteOffset, r.symbolName, static_cast<uint16_t>(r.kind)});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list the
// codegen's debugSymbols_ collects.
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

std::string assemble(const std::string &asmText, I8086OutputFormat format, bool allowExternal,
                     uint16_t machineType, bool allow286) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal, allow286);
    assembler.run(lines);
    switch (format) {
        case I8086OutputFormat::Bin: {
            const auto &bytes = assembler.bytes();
            return std::string(bytes.begin(), bytes.end());
        }
        case I8086OutputFormat::Coff:
            return CoffFormatWriter().write(buildObjectFile(assembler, machineType));
        case I8086OutputFormat::Elf:
            return ElfFormatWriter().write(buildObjectFile(assembler, machineType));
    }
    fail("unknown output format");
}

ObjectFile assembleObject(const std::string &asmText, uint16_t machineType, bool allow286) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true, allow286);
    assembler.run(lines);
    return buildObjectFile(assembler, machineType);
}

std::string assembleDebugMap(const std::string &asmText, const std::string &sourcePath,
                             const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal,
                             bool allow286) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal, allow286);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace

std::string assembleI8086(const std::string &asmText, I8086OutputFormat format, bool allowExternal,
                          uint16_t machineType) {
    return assemble(asmText, format, allowExternal, machineType, /*allow286=*/false);
}

ObjectFile assembleI8086Object(const std::string &asmText, uint16_t machineType) {
    return assembleObject(asmText, machineType, /*allow286=*/false);
}

std::string assembleI8086DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    return assembleDebugMap(asmText, sourcePath, symbols, allowExternal, /*allow286=*/false);
}

std::string assembleI286(const std::string &asmText, I8086OutputFormat format, bool allowExternal,
                         uint16_t machineType) {
    return assemble(asmText, format, allowExternal, machineType, /*allow286=*/true);
}

ObjectFile assembleI286Object(const std::string &asmText, uint16_t machineType) {
    return assembleObject(asmText, machineType, /*allow286=*/true);
}

std::string assembleI286DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    return assembleDebugMap(asmText, sourcePath, symbols, allowExternal, /*allow286=*/true);
}

}  // namespace rcc
