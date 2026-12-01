#include "I8008Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <optional>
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

// `msg` without the "I8008Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("I8008Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

// --- Parsing, via the one shared grammar/rccasm/RccAsm.g4 -----------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Db, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;                              // DebugLine
    std::string equateName;                         // Equate
    std::vector<std::vector<Syllable>> exprList;    // Equate (1)/Org (1)/Db (N)/Dw (N)
    std::string mnemonic;                           // Instr
    std::vector<std::vector<Syllable>> operands;    // Instr
    int srcLine = 0;                                // C source line inside an asm block, else 0
    std::string text;                               // the statement's own text, for error messages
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

std::vector<Syllable> buildOperand(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) fail("bracketed memory operands aren't part of this target's dialect - 8008 memory access "
                               "always goes through H,L (register m), never a bracketed symbol");
    return exprToSyllables(ctx->expr());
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
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        fail("'times' isn't part of this target's dialect");
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) fail("'org' needs a plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "db") {
        line.kind = Line::Db;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    // "dw" writes a full 16-bit value low byte then high byte (unlike `db`, its expression may be any 16-bit
    // value, symbol address included).
    if (mnemonic == "dw") {
        line.kind = Line::Dw;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address, N) for the
    // debug map.
    if (mnemonic == "__line") {
        if (instr->operand().empty() || instr->operand(0)->LBRACKET()) {
            fail("__line takes exactly one bare non-negative number");
        }
        std::vector<Syllable> syls = exprToSyllables(instr->operand(0)->expr());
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

std::string exprKey(const std::vector<Syllable> &syls) {
    std::string k;
    for (const auto &s : syls) {
        if (s.sign) k += s.sign;
        k += s.kind == SylKind::Group ? "(" + exprKey(s.group) + ")" : s.text;
        k += ' ';
    }
    return k;
}

std::optional<std::string> asBareIdent(const std::vector<Syllable> &operand) {
    if (operand.size() != 1) return std::nullopt;
    const Syllable &s = operand[0];
    if (s.sign != 0 || s.kind != SylKind::Symbol) return std::nullopt;
    return toLower(s.text);
}

// --- The instruction table ------------------------------------------------
//
// Operand shape of one mnemonic spelling. `opcode` is the whole instruction byte for Implied, and the base the
// operand's field is ORed into for the others.
enum class Form {
    Implied,  // no operand
    Imm8,     // opcode, 8-bit immediate
    Addr,     // opcode, 14-bit address (little-endian, two bytes)
    Rst,      // 00 AAA 101, AAA = vector number
    Inp,      // 01 00M MM1, port 0-7
    Out,      // 01 RRM MM1, port 8-31
    AluReg,   // 10 PPP SSS, one register operand
    IncDec,   // 00 DDD 00x, one register operand (b/c/d/e/h/l only)
    Mov,      // 11 DDD SSS, two register operands
    Mvi,      // 00 DDD 110, register and 8-bit immediate
    MviLo,    // as Mvi, immediate = low byte of a 16-bit expression
    MviHi,    // as Mvi, immediate = high byte of a 16-bit expression
};

struct Encoding {
    Form form;
    uint8_t opcode;
};

size_t operandCount(Form f) {
    switch (f) {
        case Form::Implied: return 0;
        case Form::Mov:
        case Form::Mvi:
        case Form::MviLo:
        case Form::MviHi: return 2;
        default: return 1;
    }
}

constexpr const char *kRegLetters = "abcdehlm";

// Both spellings of the 8008 instruction set: Intel's original MCS-8 mnemonics (LAB, LMI, INB, ADM, NDI, JFC,
// CTZ, RFP, INP ...), where every register and condition is part of the mnemonic, and the later 8080-style
// mnemonics (mov a,b / mvi m,n / inr b / add m / ani / jnc / ctz-as-cz / rpo / in ...). A few names exist in both
// with a different operand count - ADD/SUB/SBB/ORA/XRA (classic: no operand, register in the name; 8080-style:
// one register operand) and CPE (classic: compare E; 8080-style: call if parity even) - so the table maps each
// name to every form it has and the operand count picks one.
const std::unordered_map<std::string, std::vector<Encoding>> &instructionTable() {
    static const std::unordered_map<std::string, std::vector<Encoding>> table = [] {
        std::unordered_map<std::string, std::vector<Encoding>> t;
        auto add = [&t](const std::string &name, Form form, int opcode) {
            t[name].push_back({form, static_cast<uint8_t>(opcode)});
        };
        auto reg = [](int code) { return std::string(1, kRegLetters[code]); };

        // Classic index-register group.
        for (int d = 0; d < 8; d++) {
            for (int s = 0; s < 8; s++) {
                if (d == 7 && s == 7) continue;  // 0xFF is HLT
                add("l" + reg(d) + reg(s), Form::Implied, 0xC0 | (d << 3) | s);
            }
            add("l" + reg(d) + "i", Form::Imm8, 0x06 | (d << 3));
        }
        for (int r = 1; r <= 6; r++) {
            add("in" + reg(r), Form::Implied, r << 3);
            add("dc" + reg(r), Form::Implied, (r << 3) | 1);
        }

        // Classic accumulator group: register/memory forms and immediate forms.
        static const char *const aluClassic[8] = {"ad", "ac", "su", "sb", "nd", "xr", "or", "cp"};
        for (int op = 0; op < 8; op++) {
            for (int r = 0; r < 8; r++) add(aluClassic[op] + reg(r), Form::Implied, 0x80 | (op << 3) | r);
            add(std::string(aluClassic[op]) + "i", Form::Imm8, (op << 3) | 0x04);
        }
        add("ani", Form::Imm8, 0x24);

        // 8080-style accumulator group (`and`/`xor`/`or` are this dialect's own long spellings of ana/xra/ora).
        static const char *const alu8080[8] = {"add", "adc", "sub", "sbb", "ana", "xra", "ora", "cmp"};
        for (int op = 0; op < 8; op++) add(alu8080[op], Form::AluReg, 0x80 | (op << 3));
        add("and", Form::AluReg, 0xA0);
        add("xor", Form::AluReg, 0xA8);
        add("or", Form::AluReg, 0xB0);

        add("mov", Form::Mov, 0xC0);
        add("mvi", Form::Mvi, 0x06);
        add("mvilo", Form::MviLo, 0x06);
        add("mvihi", Form::MviHi, 0x06);
        add("inr", Form::IncDec, 0x00);
        add("dcr", Form::IncDec, 0x01);

        add("rlc", Form::Implied, 0x02);
        add("rrc", Form::Implied, 0x0A);
        add("ral", Form::Implied, 0x12);
        add("rar", Form::Implied, 0x1A);
        add("hlt", Form::Implied, 0x00);
        add("nop", Form::Implied, 0xC0);  // LAA, the conventional 8008 no-op

        // Program-counter group. Condition field CC: 0 carry, 1 zero, 2 sign, 3 parity; bit 5 selects
        // "if true" over "if false".
        add("jmp", Form::Addr, 0x44);
        add("cal", Form::Addr, 0x46);
        add("call", Form::Addr, 0x46);
        add("ret", Form::Implied, 0x07);
        add("rst", Form::Rst, 0x05);
        static const char *const condClassic[4] = {"c", "z", "s", "p"};
        static const char *const condFalse8080[4] = {"nc", "nz", "p", "po"};
        static const char *const condTrue8080[4] = {"c", "z", "m", "pe"};
        for (int cc = 0; cc < 4; cc++) {
            add(std::string("jf") + condClassic[cc], Form::Addr, 0x40 | (cc << 3));
            add(std::string("jt") + condClassic[cc], Form::Addr, 0x60 | (cc << 3));
            add(std::string("cf") + condClassic[cc], Form::Addr, 0x42 | (cc << 3));
            add(std::string("ct") + condClassic[cc], Form::Addr, 0x62 | (cc << 3));
            add(std::string("rf") + condClassic[cc], Form::Implied, 0x03 | (cc << 3));
            add(std::string("rt") + condClassic[cc], Form::Implied, 0x23 | (cc << 3));
            add(std::string("j") + condFalse8080[cc], Form::Addr, 0x40 | (cc << 3));
            add(std::string("j") + condTrue8080[cc], Form::Addr, 0x60 | (cc << 3));
            add(std::string("c") + condFalse8080[cc], Form::Addr, 0x42 | (cc << 3));
            add(std::string("c") + condTrue8080[cc], Form::Addr, 0x62 | (cc << 3));
            add(std::string("r") + condFalse8080[cc], Form::Implied, 0x03 | (cc << 3));
            add(std::string("r") + condTrue8080[cc], Form::Implied, 0x23 | (cc << 3));
        }

        add("inp", Form::Inp, 0x41);
        add("in", Form::Inp, 0x41);
        add("out", Form::Out, 0x41);
        return t;
    }();
    return table;
}

// Spellings that look like an 8008 instruction but name an encoding the chip doesn't have.
const std::unordered_map<std::string, std::string> &impossibleSpellings() {
    static const std::unordered_map<std::string, std::string> table = {
        {"ina", "the 8008 can't increment A (00 000 000 is HLT)"},
        {"dca", "the 8008 can't decrement A (00 000 001 is HLT)"},
        {"inm", "the 8008 can't increment memory (00 111 000 is undefined)"},
        {"dcm", "the 8008 can't decrement memory (00 111 001 is undefined)"},
        {"lmm", "11 111 111 is HLT, not a load"},
        {"push", "the 8008 has no stack pointer; its return-address stack is reachable only by CAL/RST/RET"},
        {"pop", "the 8008 has no stack pointer; its return-address stack is reachable only by CAL/RST/RET"},
    };
    return table;
}

// A pending fixup, turned into a real ObjRelocation once assembly is done; `kind` distinguishes this dialect's
// three relocation kinds.
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
    uint16_t kind;
};

std::string hex(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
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
    // (address, source line) pairs recorded from every "__line N" pseudo-op, in program order (which is also
    // address order).
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void pass(const std::vector<Line> &lines) {
        bytes_.clear();
        relocations_.clear();
        debugLines_.clear();
        equateNames_.clear();
        offset_ = 0;
        orgBase_ = 0;
        pendingHi_.reset();
        const Line *hiLine = nullptr;  // the line of the mvihi in pendingHi_
        auto failAtHiLine = [&] {
            if (hiLine->srcLine <= 0) fail(unpairedHiMessage());
            fail(withSourceLine(hiLine->srcLine, hiLine->text, unpairedHiMessage()));
        };
        for (const auto &line : lines) {
            if (!hiPairingOk(line)) failAtHiLine();
            try {
                processLine(line);
            } catch (const AsmError &e) {
                if (line.srcLine <= 0) throw;
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
            if (pendingHi_ && hiLine == nullptr) hiLine = &line;
            if (!pendingHi_) hiLine = nullptr;
        }
        if (pendingHi_) failAtHiLine();
    }

    // The linker relocates a `mvihi`'s high byte by carrying out of the low-byte addition at the operand two bytes
    // later, so in object mode a relocated `mvihi r, X` must be followed directly by `mvilo r2, X`.
    static std::string unpairedHiMessage() {
        return "'mvihi' of a relocatable address must be followed directly by 'mvilo' of the same expression "
               "(mvihi r, X then mvilo r2, X), so the linker can carry out of the low byte";
    }
    bool hiPairingOk(const Line &line) {
        if (!pendingHi_) return true;
        bool emits = line.kind == Line::Instr || line.kind == Line::Db || line.kind == Line::Dw ||
                     line.kind == Line::Org;
        if (!emits) return true;
        if (line.kind == Line::Instr && line.mnemonic == "mvilo" && line.operands.size() == 2 &&
            exprKey(line.operands[1]) == *pendingHi_) {
            pendingHi_.reset();
            return true;
        }
        return false;
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate:
                labels_[line.equateName] = evalExpr(line.exprList.at(0));
                // A compile-time constant, the same in every object regardless of where it's linked - never needs
                // a `..` base-shift relocation (see resolveSyllable()).
                equateNames_.insert(line.equateName);
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emitByteOperand(e);
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit16(e, "dw");
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // In object mode (`allowExternal_`), any local-address reference, not just an external one, needs a relocation
    // once linked, since the final load address isn't known yet.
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

    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal = nullptr, bool *wasLocalAddress = nullptr) {
        if (syl.kind == SylKind::Group) return evalExpr(syl.group);
        if (syl.kind == SylKind::Number) {
            const std::string &t = syl.text;
            bool isHex = t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X');
            unsigned long long v = 0;
            try {
                v = std::stoull(isHex ? t.substr(2) : t, nullptr, isHex ? 16 : 10);
            } catch (const std::out_of_range &) {
                fail("number '" + t + "' is too large");
            }
            if (v > 0xFFFFFFFFull) fail("number '" + t + "' is too large");
            return static_cast<uint32_t>(v);
        }
        auto it = labels_.find(syl.text);
        if (it != labels_.end()) {
            if (allowExternal_ && wasLocalAddress && !equateNames_.count(syl.text)) *wasLocalAddress = true;
            return it->second;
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

    // --- byte emission --------------------------------------------

    void emit8(uint8_t b) {
        if (stage_ == 2 && orgBase_ + offset_ > 0x3FFF) {
            fail("address " + hex(orgBase_ + offset_) + " is past the end of the 8008's 14-bit address space");
        }
        bytes_.push_back(b);
        offset_ += 1;
    }

    static bool fitsByte(uint32_t v) {
        auto s = static_cast<int32_t>(v);
        return s >= -128 && s <= 255;
    }

    void emitByteOperand(const std::vector<Syllable> &e) {
        uint32_t v = evalExpr(e);
        if (stage_ == 2 && !fitsByte(v)) fail("'db' value doesn't fit in a byte (-128..255)");
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // A register name where a value belongs (`mvi a, b`, `jmp h`, `out c`) - the 8008 has no register-indirect
    // jump, I/O or immediate form. A label that happens to share a register's name is still a value.
    void rejectRegister(const std::vector<Syllable> &e, const std::string &mnemonic, const std::string &what) {
        if (stage_ != 2) return;
        auto name = asBareIdent(e);
        if (!name || name->size() != 1 || std::string("abcdehlm").find((*name)[0]) == std::string::npos) return;
        if (labels_.count(e[0].text)) return;
        fail("'" + mnemonic + "': '" + *name + "' is a register; this operand must be " + what);
    }

    // An 8-bit immediate (`mvi`, `adi`, `lai`, ...): a constant in -128..255. A relocatable address has no
    // single-byte value, so it must go through `mvilo`/`mvihi` instead.
    void emitImm8(const std::vector<Syllable> &e, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        rejectRegister(e, mnemonic, "an 8-bit value");
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (allowExternal_ && (needsBaseShift || !externalName.empty())) {
                fail("'" + mnemonic + "': a relocatable address doesn't fit in a byte - use mvilo/mvihi for its "
                     "low/high byte");
            }
            if (!fitsByte(v)) {
                fail("'" + mnemonic + "': immediate " + std::to_string(static_cast<int32_t>(v)) +
                     " doesn't fit in a byte (-128..255)");
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // `mvilo`'s immediate operand - the low byte of whatever `e` resolves to.
    void emitImmLow(const std::vector<Syllable> &e) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..", kI8008RelocAbs16Lo});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kI8008RelocAbs16Lo});
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }
    // `mvihi`'s immediate operand - the high byte.
    void emitImmHigh(const std::vector<Syllable> &e) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2 && allowExternal_) {
            if (needsBaseShift) relocations_.push_back({offset_, "..", kI8008RelocAbs16Hi});
            if (!externalName.empty()) relocations_.push_back({offset_, externalName, kI8008RelocAbs16Hi});
            if (needsBaseShift || !externalName.empty()) pendingHi_ = exprKey(e);
        }
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // A full 16-bit value, little-endian. A jump/call target (`mnemonic` other than "dw") must lie in the 8008's
    // 14-bit address space.
    void emit16(const std::vector<Syllable> &e, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        if (mnemonic != "dw") rejectRegister(e, mnemonic, "an address");
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (mnemonic == "dw") {
                auto s = static_cast<int32_t>(v);
                if (s < -32768 || s > 0xFFFF) fail("'dw' value doesn't fit in 16 bits");
            } else if (v > 0x3FFF) {
                fail("'" + mnemonic + "': target " + hex(v) + " is outside the 8008's 14-bit address space "
                     "(0x0000-0x3fff)");
            }
            if (allowExternal_) {
                if (needsBaseShift) relocations_.push_back({offset_, "..", kI8008RelocAbs16});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName, kI8008RelocAbs16});
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // A port number, vector number or similar small field: a plain constant, never a relocatable address.
    uint32_t constantField(const std::vector<Syllable> &e, const std::string &mnemonic, const std::string &what) {
        std::string externalName;
        bool needsBaseShift = false;
        rejectRegister(e, mnemonic, "a constant " + what);
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2 && (needsBaseShift || !externalName.empty())) {
            fail("'" + mnemonic + "': the " + what + " must be a constant, not an address");
        }
        return v;
    }

    // --- operand helpers --------------------------------------------

    // The 8008's r/M register field: a=0,b=1,c=2,d=3,e=4,h=5,l=6,m=7 (memory via HL) - different from the 8080/Z80.
    uint8_t regCode(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        auto name = asBareIdent(operand);
        if (!name) fail("'" + mnemonic + "' needs a register name (a/b/c/d/e/h/l/m), not an expression");
        static const std::unordered_map<std::string, uint8_t> table = {
            {"a", 0}, {"b", 1}, {"c", 2}, {"d", 3}, {"e", 4}, {"h", 5}, {"l", 6}, {"m", 7},
        };
        auto it = table.find(*name);
        if (it == table.end()) fail("'" + mnemonic + "': '" + *name + "' isn't a register (a/b/c/d/e/h/l/m)");
        return it->second;
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<std::vector<Syllable>> &ops) {
        if (auto bad = impossibleSpellings().find(mnemonic); bad != impossibleSpellings().end()) {
            fail("'" + mnemonic + "' isn't an 8008 instruction - " + bad->second);
        }
        auto it = instructionTable().find(mnemonic);
        if (it == instructionTable().end()) fail("unknown instruction '" + mnemonic + "'");

        const Encoding *enc = nullptr;
        for (const Encoding &candidate : it->second) {
            if (operandCount(candidate.form) == ops.size()) enc = &candidate;
        }
        if (enc == nullptr) {
            std::vector<size_t> counts;
            for (const Encoding &candidate : it->second) counts.push_back(operandCount(candidate.form));
            std::sort(counts.begin(), counts.end());
            counts.erase(std::unique(counts.begin(), counts.end()), counts.end());
            std::string want;
            for (size_t i = 0; i < counts.size(); i++) {
                if (i > 0) want += " or ";
                want += std::to_string(counts[i]);
            }
            fail("'" + mnemonic + "' takes " + want + " operand(s), not " + std::to_string(ops.size()));
        }

        switch (enc->form) {
            case Form::Implied:
                emit8(enc->opcode);
                return;
            case Form::Imm8:
                emit8(enc->opcode);
                emitImm8(ops[0], mnemonic);
                return;
            case Form::Addr:
                emit8(enc->opcode);
                emit16(ops[0], mnemonic);
                return;
            case Form::Rst: {
                // Accepts either the vector number (0-7) or its address (0, 8, ... 56).
                uint32_t v = constantField(ops[0], mnemonic, "restart vector");
                uint32_t n = v;
                if (v >= 8 && v <= 56 && v % 8 == 0) n = v / 8;
                if (stage_ == 2 && n > 7) {
                    fail("'rst': " + std::to_string(static_cast<int32_t>(v)) +
                         " isn't a restart vector (0-7, or address 0/8/16/.../56)");
                }
                emit8(static_cast<uint8_t>(enc->opcode | ((n & 7) << 3)));
                return;
            }
            case Form::Inp:
            case Form::Out: {
                bool in = enc->form == Form::Inp;
                uint32_t port = constantField(ops[0], mnemonic, "port number");
                uint32_t lo = in ? 0 : 8, hi = in ? 7 : 31;
                if (stage_ == 2 && (port < lo || port > hi)) {
                    fail("'" + mnemonic + "': port " + std::to_string(static_cast<int32_t>(port)) + " is out of range (" +
                         std::to_string(lo) + "-" + std::to_string(hi) + ")");
                }
                emit8(static_cast<uint8_t>(enc->opcode | ((port & 31) << 1)));
                return;
            }
            case Form::AluReg:
                emit8(static_cast<uint8_t>(enc->opcode | regCode(ops[0], mnemonic)));
                return;
            case Form::IncDec: {
                uint8_t r = regCode(ops[0], mnemonic);
                if (r == 0 || r == 7) {
                    fail("'" + mnemonic + "' can't target '" + std::string(1, kRegLetters[r]) +
                         "' - the 8008 can only increment/decrement b/c/d/e/h/l");
                }
                emit8(static_cast<uint8_t>((r << 3) | enc->opcode));
                return;
            }
            case Form::Mov: {
                uint8_t dst = regCode(ops[0], mnemonic);
                uint8_t src = regCode(ops[1], mnemonic);
                if (dst == 7 && src == 7) fail("'mov m, m' isn't valid - that opcode (0xff) is HLT, not a move");
                emit8(static_cast<uint8_t>(enc->opcode | (dst << 3) | src));
                return;
            }
            case Form::Mvi:
            case Form::MviLo:
            case Form::MviHi: {
                uint8_t dst = regCode(ops[0], mnemonic);
                emit8(static_cast<uint8_t>(enc->opcode | (dst << 3)));
                if (enc->form == Form::Mvi) {
                    emitImm8(ops[1], mnemonic);
                } else if (enc->form == Form::MviLo) {
                    emitImmLow(ops[1]);
                } else {
                    emitImmHigh(ops[1]);
                }
                return;
            }
        }
    }

    std::optional<std::string> pendingHi_;  // a relocated mvihi's expression, until its mvilo partner
    std::unordered_set<std::string> equateNames_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    bool allowExternal_;
    std::vector<uint8_t> bytes_;
    std::unordered_map<std::string, uint32_t> labels_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
};

// Builds the format-neutral ObjectFile a completed object-mode Assembler produced.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kI8008CoffMachine;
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.cpp's own
// writeDebugMap(), which this mirrors - minus any RELATIVE-flag/base-shift
// handling, since labels() already holds plain final addresses for a
// whole-program org <realBase> compile). `symbols` is the exact
// (label, isFunc) list the codegen's own debugSymbols_ collects, not a
// prefix guess over every label this assembler ever sees.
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

std::string assembleI8008(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleI8008DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleI8008Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
