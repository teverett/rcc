#include "I8080Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"

namespace rcc {

namespace {

// `msg` without the "I8080Assembler: " prefix, so an error inside an asm block can be re-thrown
// with its C source line in front.
struct AsmError : std::runtime_error {
    explicit AsmError(const std::string &m) : std::runtime_error("I8080Assembler: " + m), msg(m) {}
    std::string msg;
};

[[noreturn]] void fail(const std::string &msg) { throw AsmError(msg); }

std::string hex(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << v;
    return o.str();
}

// --- Parsing, via the shared grammar/rccasm/RccAsm.g4 ----------------------------

enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
    std::vector<Syllable> group;
};

struct Line {
    std::vector<std::string> labels;
    enum Kind { None, Org, Db, Dw, Instr, DebugLine } kind = None;
    int debugLine = 0;                              // DebugLine
    std::vector<std::vector<Syllable>> exprList;    // Org (1) / Db (N) / Dw (N)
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
    if (ctx->LBRACKET()) fail("bracketed memory operands aren't part of this target's dialect - 8080 memory access "
                               "always goes through a named register (m/b/d), never a bracketed symbol");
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
    if (dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        fail("'='-style equates aren't part of this target's dialect - every 8080 pseudo-register here is a plain "
             "memory label (see I8080Codegen.h), never a fixed compile-time equate");
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        fail("'times' isn't part of this target's dialect");
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) fail("internal: unhandled statement alternative");

    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (instr->operand().size() != 1 || instr->operand(0)->LBRACKET()) fail("'org' needs one plain address operand");
        line.exprList.push_back(exprToSyllables(instr->operand(0)->expr()));
        return line;
    }
    if (mnemonic == "db") {
        line.kind = Line::Db;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }
    // `dw` writes a full little-endian 16-bit data word (any 16-bit value, a symbol's address
    // included).
    if (mnemonic == "dw") {
        line.kind = Line::Dw;
        for (auto *op : instr->operand()) line.exprList.push_back(buildOperand(op));
        return line;
    }

    // "__line N" is a debug-map-only pseudo-op: it emits nothing and records (current address, N)
    // for the debug map.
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

// A single-syllable, unsigned, bare-identifier operand - the shape a register name always
// takes. Returns its lowercased text, or nullopt if the operand isn't that shape.
std::optional<std::string> asBareIdent(const std::vector<Syllable> &operand) {
    if (operand.size() != 1) return std::nullopt;
    const Syllable &s = operand[0];
    if (s.sign != 0 || s.kind != SylKind::Symbol) return std::nullopt;
    return toLower(s.text);
}

bool isRegisterName(const std::string &name) {
    static const char *const names[] = {"a", "b", "c", "d", "e", "h", "l", "m", "sp", "psw"};
    return std::find(std::begin(names), std::end(names), name) != std::end(names);
}

// One pending fixup that assembleI8080Object() turns into a real ObjRelocation once assembly is
// done - `byteOffset` into `bytes()`, `symbolName` the reference that couldn't be resolved
// locally (or the reserved pseudo-symbol ".." for a same-file address's needed base-shift).
struct Relocation {
    uint32_t byteOffset;
    std::string symbolName;
};

// --- The instruction table ------------------------------------------------
//
// Operand shape of one mnemonic. `opcode` is the whole instruction byte for Implied, and the
// base the operand's field is ORed into for the others.
enum class Form {
    Implied,    // no operand
    Imm8,       // opcode, 8-bit immediate
    Addr,       // opcode, 16-bit address (little-endian)
    Port,       // opcode, 8-bit port number (IN/OUT)
    Rst,        // 11 NNN 111, NNN = restart vector
    AluReg,     // 10 PPP SSS - SSS = r/M
    IncDec,     // 00 DDD 10x - DDD = r/M
    Mov,        // 01 DDD SSS
    Mvi,        // 00 DDD 110, imm8
    Lxi,        // 00 RP0 001, imm16 - RP = b/d/h/sp
    PairSP,     // 00 RP? ??? - RP = b/d/h/sp (INX/DCX/DAD)
    PairPSW,    // 11 RP0 ?01 - RP = b/d/h/psw (PUSH/POP)
    PairBD,     // 000 R? 010 - R = b/d (LDAX/STAX)
};

size_t operandCount(Form f) {
    switch (f) {
        case Form::Implied:
            return 0;
        case Form::Mov:
        case Form::Mvi:
        case Form::Lxi:
            return 2;
        default:
            return 1;
    }
}

struct Encoding {
    Form form;
    uint8_t opcode;
};

const std::unordered_map<std::string, Encoding> &instructionTable() {
    static const std::unordered_map<std::string, Encoding> table = [] {
        std::unordered_map<std::string, Encoding> t = {
            {"nop", {Form::Implied, 0x00}},  {"hlt", {Form::Implied, 0x76}},  {"ei", {Form::Implied, 0xFB}},
            {"di", {Form::Implied, 0xF3}},   {"rlc", {Form::Implied, 0x07}},  {"rrc", {Form::Implied, 0x0F}},
            {"ral", {Form::Implied, 0x17}},  {"rar", {Form::Implied, 0x1F}},  {"daa", {Form::Implied, 0x27}},
            {"cma", {Form::Implied, 0x2F}},  {"stc", {Form::Implied, 0x37}},  {"cmc", {Form::Implied, 0x3F}},
            {"xchg", {Form::Implied, 0xEB}}, {"xthl", {Form::Implied, 0xE3}}, {"sphl", {Form::Implied, 0xF9}},
            {"pchl", {Form::Implied, 0xE9}}, {"ret", {Form::Implied, 0xC9}},
            {"lda", {Form::Addr, 0x3A}},     {"sta", {Form::Addr, 0x32}},     {"lhld", {Form::Addr, 0x2A}},
            {"shld", {Form::Addr, 0x22}},    {"jmp", {Form::Addr, 0xC3}},     {"call", {Form::Addr, 0xCD}},
            {"in", {Form::Port, 0xDB}},      {"out", {Form::Port, 0xD3}},     {"rst", {Form::Rst, 0xC7}},
            {"mov", {Form::Mov, 0x40}},      {"mvi", {Form::Mvi, 0x06}},      {"inr", {Form::IncDec, 0x04}},
            {"dcr", {Form::IncDec, 0x05}},   {"lxi", {Form::Lxi, 0x01}},      {"inx", {Form::PairSP, 0x03}},
            {"dcx", {Form::PairSP, 0x0B}},   {"dad", {Form::PairSP, 0x09}},   {"push", {Form::PairPSW, 0xC5}},
            {"pop", {Form::PairPSW, 0xC1}},  {"ldax", {Form::PairBD, 0x0A}},  {"stax", {Form::PairBD, 0x02}},
        };
        const char *alu[] = {"add", "adc", "sub", "sbb", "ana", "xra", "ora", "cmp"};
        const char *aluImm[] = {"adi", "aci", "sui", "sbi", "ani", "xri", "ori", "cpi"};
        // CCC: NZ Z NC C PO PE P M = 000..111.
        const char *cond[] = {"nz", "z", "nc", "c", "po", "pe", "p", "m"};
        for (int i = 0; i < 8; i++) {
            auto ccc = static_cast<uint8_t>(i << 3);
            t[alu[i]] = {Form::AluReg, static_cast<uint8_t>(0x80 | ccc)};
            t[aluImm[i]] = {Form::Imm8, static_cast<uint8_t>(0xC6 | ccc)};
            t[std::string("j") + cond[i]] = {Form::Addr, static_cast<uint8_t>(0xC2 | ccc)};
            t[std::string("c") + cond[i]] = {Form::Addr, static_cast<uint8_t>(0xC4 | ccc)};
            t[std::string("r") + cond[i]] = {Form::Implied, static_cast<uint8_t>(0xC0 | ccc)};
        }
        return t;
    }();
    return table;
}

// Mnemonics of the 8080's relatives that don't exist on the 8080 itself.
const std::unordered_map<std::string, std::string> &foreignMnemonics() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        const char *z80[] = {"ld",   "jr",   "djnz", "ex",   "exx",  "im",   "ldi",  "ldir", "ldd",  "lddr",
                             "cpir", "cpd",  "cpdr", "ini",  "inir", "ind",  "indr", "outi", "otir", "outd",
                             "otdr", "neg",  "reti", "retn", "rld",  "rrd",  "bit",  "set",  "res",  "rl",
                             "rr",   "rlca", "rrca", "rla",  "rra",  "sla",  "sra",  "srl",  "sll",  "cpl",
                             "scf",  "ccf",  "halt", "and",  "or",   "xor",  "inc",  "dec",  "sbc"};
        for (const char *m : z80) t[m] = "it's a Z80 mnemonic; this target accepts only Intel 8080 mnemonics";
        for (const char *m : {"rim", "sim"}) t[m] = "it exists only on the 8085";
        for (const char *m : {"dsub", "arhl", "rdel", "ldhi", "ldsi", "rstv", "shlx", "lhlx", "jnk", "jk", "jnx5",
                              "jx5"}) {
            t[m] = "it's an undocumented 8085 instruction";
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
    // (address, source line) pairs recorded from every "__line N" pseudo-op, in program order
    // (which is also address order).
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
                if (line.srcLine <= 0) throw;
                fail(withSourceLine(line.srcLine, line.text, e.msg));
            }
        }
    }

    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) labels_[lbl] = orgBase_ + offset_;
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Org:
                orgBase_ = evalExpr(line.exprList.at(0));
                if (stage_ == 2 && orgBase_ > 0xFFFF) fail("'org' address " + hex(orgBase_) + " is past 0xffff");
                return;
            case Line::Db:
                for (const auto &e : line.exprList) emitByteOperand(e);
                return;
            case Line::Dw:
                for (const auto &e : line.exprList) emit16(e, "dw", Range::Data);
                return;
            case Line::Instr:
                encodeInstr(line.mnemonic, line.operands);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    // In object mode (`allowExternal_`), any local-address reference, not just an external one,
    // needs a relocation once linked, since the final load address isn't known yet. Local
    // addresses count +1 when added and -1 when subtracted, so a difference of two labels is a
    // plain constant; at most one external symbol may appear, and only added.
    uint32_t evalExpr(const std::vector<Syllable> &syls, std::string *externalName = nullptr,
                       bool *needsBaseShift = nullptr) {
        int localWeight = 0;
        std::string external;
        uint32_t v = evalTerms(syls, false, localWeight, external);
        if (stage_ == 2 && allowExternal_) {
            if (localWeight != 0 && localWeight != 1) {
                fail("this expression combines relocatable addresses in a way the linker can't patch");
            }
            if (!external.empty() && localWeight != 0) {
                fail("this expression adds a local address to external symbol '" + external +
                     "', which the linker can't patch");
            }
        }
        if (externalName) *externalName = external;
        if (needsBaseShift) *needsBaseShift = localWeight == 1;
        return v;
    }

    uint32_t evalTerms(const std::vector<Syllable> &syls, bool negated, int &localWeight, std::string &external) {
        uint32_t total = 0;
        for (const auto &syl : syls) {
            bool neg = negated != (syl.sign == '-');
            uint32_t v = 0;
            if (syl.kind == SylKind::Group) {
                v = evalTerms(syl.group, neg, localWeight, external);
                // evalTerms already applied `neg` inside the group.
                total += v;
                continue;
            }
            if (syl.kind == SylKind::Number) {
                v = parseNumber(syl.text);
            } else if (auto it = labels_.find(syl.text); it != labels_.end()) {
                v = it->second;
                if (allowExternal_) localWeight += neg ? -1 : 1;
            } else if (stage_ == 2) {
                if (!allowExternal_) fail("undefined symbol '" + syl.text + "'");
                if (neg) fail("external symbol '" + syl.text + "' can't be subtracted");
                if (!external.empty()) {
                    fail("an expression can refer to only one external symbol ('" + external + "' and '" + syl.text +
                         "')");
                }
                external = syl.text;
            }
            total = neg ? total - v : total + v;
        }
        return total;
    }

    static uint32_t parseNumber(const std::string &t) {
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

    // --- byte emission --------------------------------------------

    void emit8(uint8_t b) {
        if (stage_ == 2 && orgBase_ + offset_ > 0xFFFF) {
            fail("address " + hex(orgBase_ + offset_) + " is past the end of the 8080's 64KB address space");
        }
        bytes_.push_back(b);
        offset_ += 1;
    }

    static bool fitsByte(uint32_t v) {
        auto s = static_cast<int32_t>(v);
        return s >= -128 && s <= 255;
    }

    void emitByteOperand(const std::vector<Syllable> &e) {
        std::string externalName;
        bool needsBaseShift = false;
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (allowExternal_ && (needsBaseShift || !externalName.empty())) {
                fail("'db': a relocatable address doesn't fit in a byte - use 'dw'");
            }
            if (!fitsByte(v)) fail("'db' value doesn't fit in a byte (-128..255)");
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // A register name where a value belongs (`mvi a, b`, `jmp h`, `out c`). A label that happens
    // to share a register's name is still a value.
    void rejectRegister(const std::vector<Syllable> &e, const std::string &mnemonic, const std::string &what) {
        if (stage_ != 2) return;
        auto name = asBareIdent(e);
        if (!name || !isRegisterName(*name) || labels_.count(e[0].text)) return;
        fail("'" + mnemonic + "': '" + *name + "' is a register; this operand must be " + what);
    }

    // An 8-bit immediate: a constant in -128..255. A relocatable address has no single-byte
    // value the linker can patch, so it's rejected in object mode.
    void emitImm8(const std::vector<Syllable> &e, const std::string &mnemonic) {
        std::string externalName;
        bool needsBaseShift = false;
        rejectRegister(e, mnemonic, "an 8-bit value");
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            if (allowExternal_ && (needsBaseShift || !externalName.empty())) {
                fail("'" + mnemonic + "': a relocatable address doesn't fit in a byte");
            }
            if (!fitsByte(v)) {
                fail("'" + mnemonic + "': immediate " + std::to_string(static_cast<int32_t>(v)) +
                     " doesn't fit in a byte (-128..255)");
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
    }

    // Address: a jump/call/load/store target, 0..0xffff. Data: an `lxi`/`dw` value, which may also
    // be a negative 16-bit constant (-32768..-1).
    enum class Range { Address, Data };

    void emit16(const std::vector<Syllable> &e, const std::string &mnemonic, Range range) {
        std::string externalName;
        bool needsBaseShift = false;
        rejectRegister(e, mnemonic, range == Range::Address ? "an address" : "a 16-bit value");
        uint32_t v = evalExpr(e, &externalName, &needsBaseShift);
        if (stage_ == 2) {
            auto s = static_cast<int32_t>(v);
            if (range == Range::Data && (s < -32768 || s > 0xFFFF)) {
                fail("'" + mnemonic + "': value " + std::to_string(s) + " doesn't fit in 16 bits (-32768..65535)");
            }
            if (range == Range::Address && v > 0xFFFF) {
                fail("'" + mnemonic + "': address " + hex(v) + " is outside the 8080's 64KB address space "
                     "(0x0000-0xffff)");
            }
            if (allowExternal_) {
                if (needsBaseShift) relocations_.push_back({offset_, ".."});
                if (!externalName.empty()) relocations_.push_back({offset_, externalName});
            }
        }
        emit8(static_cast<uint8_t>(v & 0xFF));
        emit8(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    // A port number or restart vector: a plain constant, never a relocatable address.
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

    // The 8080's r/M register field: b=0,c=1,d=2,e=3,h=4,l=5,m=6 (memory via HL),a=7.
    uint8_t reg8Code(const std::vector<Syllable> &operand, const std::string &mnemonic) {
        auto name = asBareIdent(operand);
        if (!name) fail("'" + mnemonic + "' needs a register name (a/b/c/d/e/h/l/m), not an expression");
        static const std::unordered_map<std::string, uint8_t> table = {
            {"b", 0}, {"c", 1}, {"d", 2}, {"e", 3}, {"h", 4}, {"l", 5}, {"m", 6}, {"a", 7},
        };
        auto it = table.find(*name);
        if (it == table.end()) fail("'" + mnemonic + "': '" + *name + "' isn't a register (a/b/c/d/e/h/l/m)");
        return it->second;
    }

    // A register-pair field: `names` lists the pairs the instruction accepts, in field order.
    uint8_t pairCode(const std::vector<Syllable> &operand, const std::string &mnemonic,
                     const std::vector<std::string> &names) {
        std::string list;
        for (const auto &n : names) list += (list.empty() ? "" : "/") + n;
        auto name = asBareIdent(operand);
        if (!name) fail("'" + mnemonic + "' needs a register pair (" + list + "), not an expression");
        auto it = std::find(names.begin(), names.end(), *name);
        if (it != names.end()) return static_cast<uint8_t>(it - names.begin());
        std::string hint;
        if (*name == "bc" || *name == "de" || *name == "hl" || *name == "af") {
            hint = " - the 8080 names a pair by its first register (b, d, h) or psw";
        } else if (mnemonic == "ldax" || mnemonic == "stax") {
            hint = " - LDAX/STAX address memory only through BC or DE; use MOV r,M/MOV M,r for HL";
        }
        fail("'" + mnemonic + "': '" + *name + "' isn't a register pair it accepts (" + list + ")" + hint);
    }

    void encodeInstr(const std::string &mnemonic, const std::vector<std::vector<Syllable>> &ops) {
        if (auto bad = foreignMnemonics().find(mnemonic); bad != foreignMnemonics().end()) {
            fail("'" + mnemonic + "' isn't an 8080 instruction - " + bad->second);
        }
        auto it = instructionTable().find(mnemonic);
        if (it == instructionTable().end()) fail("unknown instruction '" + mnemonic + "'");
        const Encoding &enc = it->second;
        size_t want = operandCount(enc.form);
        if (ops.size() != want) {
            fail("'" + mnemonic + "' takes " + std::to_string(want) + " operand(s), not " + std::to_string(ops.size()));
        }

        static const std::vector<std::string> pairsSP = {"b", "d", "h", "sp"};
        static const std::vector<std::string> pairsPSW = {"b", "d", "h", "psw"};
        static const std::vector<std::string> pairsBD = {"b", "d"};

        switch (enc.form) {
            case Form::Implied:
                emit8(enc.opcode);
                return;
            case Form::Imm8:
                emit8(enc.opcode);
                emitImm8(ops[0], mnemonic);
                return;
            case Form::Addr:
                emit8(enc.opcode);
                emit16(ops[0], mnemonic, Range::Address);
                return;
            case Form::Port: {
                uint32_t port = constantField(ops[0], mnemonic, "port number");
                if (stage_ == 2 && port > 0xFF) {
                    fail("'" + mnemonic + "': port " + std::to_string(static_cast<int32_t>(port)) +
                         " is out of range (0-255)");
                }
                emit8(enc.opcode);
                emit8(static_cast<uint8_t>(port & 0xFF));
                return;
            }
            case Form::Rst: {
                // Accepts either the vector number (0-7) or its address (0, 8, ... 56).
                uint32_t v = constantField(ops[0], mnemonic, "restart vector");
                uint32_t n = v;
                if (v >= 8 && v <= 56 && v % 8 == 0) n = v / 8;
                if (stage_ == 2 && n > 7) {
                    fail("'rst': " + std::to_string(static_cast<int32_t>(v)) +
                         " isn't a restart vector (0-7, or address 0/8/16/.../56)");
                }
                emit8(static_cast<uint8_t>(enc.opcode | ((n & 7) << 3)));
                return;
            }
            case Form::AluReg:
                emit8(static_cast<uint8_t>(enc.opcode | reg8Code(ops[0], mnemonic)));
                return;
            case Form::IncDec:
                emit8(static_cast<uint8_t>(enc.opcode | (reg8Code(ops[0], mnemonic) << 3)));
                return;
            case Form::Mov: {
                uint8_t dst = reg8Code(ops[0], mnemonic);
                uint8_t src = reg8Code(ops[1], mnemonic);
                if (dst == 6 && src == 6) fail("'mov m, m' isn't valid - that opcode (0x76) is HLT, not a move");
                emit8(static_cast<uint8_t>(enc.opcode | (dst << 3) | src));
                return;
            }
            case Form::Mvi:
                emit8(static_cast<uint8_t>(enc.opcode | (reg8Code(ops[0], mnemonic) << 3)));
                emitImm8(ops[1], mnemonic);
                return;
            case Form::Lxi:
                emit8(static_cast<uint8_t>(enc.opcode | (pairCode(ops[0], mnemonic, pairsSP) << 4)));
                emit16(ops[1], mnemonic, Range::Data);
                return;
            case Form::PairSP:
                emit8(static_cast<uint8_t>(enc.opcode | (pairCode(ops[0], mnemonic, pairsSP) << 4)));
                return;
            case Form::PairPSW:
                emit8(static_cast<uint8_t>(enc.opcode | (pairCode(ops[0], mnemonic, pairsPSW) << 4)));
                return;
            case Form::PairBD:
                emit8(static_cast<uint8_t>(enc.opcode | (pairCode(ops[0], mnemonic, pairsBD) << 4)));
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

// Builds the format-neutral ObjectFile a completed object-mode Assembler produced.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kI8080CoffMachine;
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
        obj.relocations.push_back({r.byteOffset, r.symbolName, kI8080RelocAbs16});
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

std::string assembleI8080(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    const auto &bytes = assembler.bytes();
    return std::string(bytes.begin(), bytes.end());
}

std::string assembleI8080DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assembleI8080Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
