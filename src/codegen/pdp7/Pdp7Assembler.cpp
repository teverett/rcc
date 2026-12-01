#include "Pdp7Assembler.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"
#include "fileformat/coff/CoffFormat.h"

namespace rcc {

namespace {

// Bit 01000000 flags a value as relative to `..`.
constexpr uint32_t RELATIVE = 01000000;
constexpr uint32_t MASK18 = 0777777;
constexpr uint32_t BASE = 0 | RELATIVE;
constexpr uint32_t kIndirectBit = 020000;
constexpr uint32_t kAddressMask = 017777;

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("Pdp7Assembler: " + msg); }

// Error raised while handling one source line; the caller adds the line's location.
struct LineError {
    std::string msg;
};
[[noreturn]] void lineFail(const std::string &msg) { throw LineError{msg}; }

// The instruction set of the DEC PDP-7 User Handbook (F-75) and the permanent symbol table of the
// PDP-7 Symbolic Assembler (Digital-7-3-S); tests/isa/pdp7.txt lists every accepted form.
//
// Mref: memory reference, `op Y` or `op i Y` (Y is a 13-bit address).
// Law: `law N` loads the instruction word itself; `lam -N` loads -N.
// Opr: operate group 1, members OR together.
// Eae: Type 177 extended arithmetic element, setup members OR with at most one command.
// Iot: one in-out transfer.
enum class Group { Mref, Law, Opr, Eae, Iot };

enum class Param {
    None,
    Address,          // required 13-bit address expression
    OptionalAddress,  // cal/sys: the hardware ignores the address part
    Count,            // EAE shift step count 0-077
    Adjust,           // EAE command with a built-in step count: an optional signed change to it
    Raw,              // opr/eae/iot: an optional raw field below the operation code
    Negative,         // lam: an optional value -1 .. -020000
};

struct Mnemonic {
    uint32_t value;
    Group group;
    Param param;
    bool indirectAllowed;
};

const std::unordered_map<std::string, Mnemonic> &mnemonics() {
    static const std::unordered_map<std::string, Mnemonic> table = {
        {"cal", {0000000, Group::Mref, Param::OptionalAddress, true}},
        {"dac", {0040000, Group::Mref, Param::Address, true}},
        {"jms", {0100000, Group::Mref, Param::Address, true}},
        {"dzm", {0140000, Group::Mref, Param::Address, true}},
        {"lac", {0200000, Group::Mref, Param::Address, true}},
        {"xor", {0240000, Group::Mref, Param::Address, true}},
        {"add", {0300000, Group::Mref, Param::Address, true}},
        {"tad", {0340000, Group::Mref, Param::Address, true}},
        {"xct", {0400000, Group::Mref, Param::Address, true}},
        {"isz", {0440000, Group::Mref, Param::Address, true}},
        {"and", {0500000, Group::Mref, Param::Address, true}},
        {"sad", {0540000, Group::Mref, Param::Address, true}},
        {"jmp", {0600000, Group::Mref, Param::Address, true}},
        // PDP-7 Unix's system call: `cal i`, the address naming the call.
        {"sys", {0020000, Group::Mref, Param::OptionalAddress, false}},

        {"law", {0760000, Group::Law, Param::Address, false}},
        {"lam", {0777777, Group::Law, Param::Negative, false}},

        {"opr", {0740000, Group::Opr, Param::Raw, false}},
        {"nop", {0740000, Group::Opr, Param::None, false}},
        {"cma", {0740001, Group::Opr, Param::None, false}},
        {"cml", {0740002, Group::Opr, Param::None, false}},
        {"oas", {0740004, Group::Opr, Param::None, false}},
        {"ral", {0740010, Group::Opr, Param::None, false}},
        {"rar", {0740020, Group::Opr, Param::None, false}},
        {"hlt", {0740040, Group::Opr, Param::None, false}},
        {"xx", {0740040, Group::Opr, Param::None, false}},
        {"sma", {0740100, Group::Opr, Param::None, false}},
        {"sza", {0740200, Group::Opr, Param::None, false}},
        {"snl", {0740400, Group::Opr, Param::None, false}},
        {"sml", {0740400, Group::Opr, Param::None, false}},
        {"skp", {0741000, Group::Opr, Param::None, false}},
        {"spa", {0741100, Group::Opr, Param::None, false}},
        {"sna", {0741200, Group::Opr, Param::None, false}},
        {"szl", {0741400, Group::Opr, Param::None, false}},
        {"spl", {0741400, Group::Opr, Param::None, false}},
        {"rtl", {0742010, Group::Opr, Param::None, false}},
        {"rtr", {0742020, Group::Opr, Param::None, false}},
        {"cll", {0744000, Group::Opr, Param::None, false}},
        {"stl", {0744002, Group::Opr, Param::None, false}},
        {"ccl", {0744002, Group::Opr, Param::None, false}},
        {"rcl", {0744010, Group::Opr, Param::None, false}},
        {"rcr", {0744020, Group::Opr, Param::None, false}},
        {"cla", {0750000, Group::Opr, Param::None, false}},
        {"clc", {0750001, Group::Opr, Param::None, false}},
        {"las", {0750004, Group::Opr, Param::None, false}},
        {"lat", {0750004, Group::Opr, Param::None, false}},
        {"glk", {0750010, Group::Opr, Param::None, false}},

        {"eae", {0640000, Group::Eae, Param::Raw, false}},
        {"lrs", {0640500, Group::Eae, Param::Count, false}},
        {"lrss", {0660500, Group::Eae, Param::Count, false}},
        {"lls", {0640600, Group::Eae, Param::Count, false}},
        {"llss", {0660600, Group::Eae, Param::Count, false}},
        {"als", {0640700, Group::Eae, Param::Count, false}},
        {"alss", {0660700, Group::Eae, Param::Count, false}},
        {"clls", {0641600, Group::Eae, Param::Count, false}},
        {"norm", {0640444, Group::Eae, Param::Adjust, false}},
        {"norms", {0660444, Group::Eae, Param::Adjust, false}},
        {"mul", {0653122, Group::Eae, Param::Adjust, false}},
        {"muls", {0657122, Group::Eae, Param::Adjust, false}},
        {"div", {0640323, Group::Eae, Param::Adjust, false}},
        {"divs", {0644323, Group::Eae, Param::Adjust, false}},
        {"idiv", {0653323, Group::Eae, Param::Adjust, false}},
        {"idivs", {0657323, Group::Eae, Param::Adjust, false}},
        {"frdiv", {0650323, Group::Eae, Param::Adjust, false}},
        {"frdivs", {0654323, Group::Eae, Param::Adjust, false}},
        {"lacq", {0641002, Group::Eae, Param::None, false}},
        {"lacs", {0641001, Group::Eae, Param::None, false}},
        {"clq", {0650000, Group::Eae, Param::None, false}},
        {"abs", {0644000, Group::Eae, Param::None, false}},
        {"gsm", {0664000, Group::Eae, Param::None, false}},
        {"osc", {0640001, Group::Eae, Param::None, false}},
        {"omq", {0640002, Group::Eae, Param::None, false}},
        {"cmq", {0640004, Group::Eae, Param::None, false}},
        {"lmq", {0652000, Group::Eae, Param::None, false}},
        {"ecla", {0641000, Group::Eae, Param::None, false}},

        {"iot", {0700000, Group::Iot, Param::Raw, false}},
        {"clsf", {0700001, Group::Iot, Param::None, false}},
        {"iof", {0700002, Group::Iot, Param::None, false}},
        {"clof", {0700004, Group::Iot, Param::None, false}},
        {"ion", {0700042, Group::Iot, Param::None, false}},
        {"clon", {0700044, Group::Iot, Param::None, false}},
        {"iton", {0700062, Group::Iot, Param::None, false}},
        {"rsf", {0700101, Group::Iot, Param::None, false}},
        {"rcf", {0700102, Group::Iot, Param::None, false}},
        {"rsa", {0700104, Group::Iot, Param::None, false}},
        {"rrb", {0700112, Group::Iot, Param::None, false}},
        {"rsb", {0700144, Group::Iot, Param::None, false}},
        {"psf", {0700201, Group::Iot, Param::None, false}},
        {"pcf", {0700202, Group::Iot, Param::None, false}},
        {"psa", {0700204, Group::Iot, Param::None, false}},
        {"pls", {0700206, Group::Iot, Param::None, false}},
        {"psb", {0700244, Group::Iot, Param::None, false}},
        {"ksf", {0700301, Group::Iot, Param::None, false}},
        {"krb", {0700312, Group::Iot, Param::None, false}},
        {"iors", {0700314, Group::Iot, Param::None, false}},
        {"tsf", {0700401, Group::Iot, Param::None, false}},
        {"tcf", {0700402, Group::Iot, Param::None, false}},
        {"tls", {0700406, Group::Iot, Param::None, false}},
        {"dxc", {0700502, Group::Iot, Param::None, false}},
        {"dxl", {0700506, Group::Iot, Param::None, false}},
        {"dxs", {0700546, Group::Iot, Param::None, false}},
        {"dyc", {0700602, Group::Iot, Param::None, false}},
        {"dyl", {0700606, Group::Iot, Param::None, false}},
        {"dys", {0700646, Group::Iot, Param::None, false}},
        {"dsf", {0700701, Group::Iot, Param::None, false}},
        {"dcf", {0700702, Group::Iot, Param::None, false}},
        {"dlb", {0700706, Group::Iot, Param::None, false}},
        {"tts", {0703301, Group::Iot, Param::None, false}},
        {"caf", {0703302, Group::Iot, Param::None, false}},
        {"skp7", {0703341, Group::Iot, Param::None, false}},
        {"sem", {0707701, Group::Iot, Param::None, false}},
        {"eem", {0707702, Group::Iot, Param::None, false}},
        {"lem", {0707704, Group::Iot, Param::None, false}},
        {"emir", {0707742, Group::Iot, Param::None, false}},
    };
    return table;
}

// PDP-7 Unix's system call numbers, used as `sys` operands. Plain symbols: a label may reuse one.
const std::unordered_map<std::string, uint32_t> &systemCallSymbols() {
    static const std::unordered_map<std::string, uint32_t> table = {
        {"save", 1},    {"getuid", 2}, {"open", 3},   {"read", 4},    {"write", 5},  {"creat", 6},
        {"seek", 7},    {"tell", 8},   {"close", 9},  {"link", 10},   {"unlink", 11}, {"setuid", 12},
        {"rename", 13}, {"exit", 14},  {"time", 15},  {"intrp", 16},  {"chdir", 17}, {"chmod", 18},
        {"chown", 19},  {"sysloc", 21}, {"capt", 23}, {"rele", 24},   {"status", 25}, {"smes", 27},
        {"rmes", 28},   {"fork", 29},
    };
    return table;
}

const Mnemonic *findMnemonic(const std::string &name) {
    auto it = mnemonics().find(name);
    return it == mnemonics().end() ? nullptr : &it->second;
}

bool isReserved(const std::string &name) { return name == "i" || findMnemonic(name) != nullptr; }

const char *groupName(Group g) {
    switch (g) {
        case Group::Mref:
            return "memory reference";
        case Group::Law:
            return "law";
        case Group::Opr:
            return "operate group";
        case Group::Eae:
            return "EAE";
        case Group::Iot:
            return "in-out transfer";
    }
    return "?";
}

// --- Parsing, via the one shared grammar/rccasm/RccAsm.g4 -----------------------
//
// An instruction is a symbol whose value is a bit pattern, so a statement's mnemonic and every
// operand syllable form one expression. Its first syllable names the instruction; `i` (anywhere)
// sets the indirect bit; further mnemonics of the same group combine with it; what remains is
// the address or parameter expression, whose syllables combine with OR (unsigned) or `+`/`-`.

enum class SylKind { Number, Symbol };
struct Syllable {
    char sign = 0;  // '+', '-', or 0 meaning "no sign" (default: OR)
    SylKind kind;
    std::string text;
};

// One mnemonic of an instruction word and the parameter syllables it took.
struct Micro {
    std::string name;
    const Mnemonic *m;
    std::vector<Syllable> param;
};

struct Segment {
    std::vector<std::string> labels;
    enum Kind { None, Assign, Data, Instr, Root, DebugLine } kind = None;
    std::string lhs;                  // Assign
    std::vector<Syllable> syllables;  // Data value; Assign rhs; Instr address expression
    std::vector<Micro> micros;        // Instr, or an Assign whose rhs is an instruction
    bool indirect = false;            // Instr
    std::string rootSymbol;           // Root
    int debugLine = 0;                // DebugLine
};

struct Line {
    std::string sourceText;  // the raw physical line, for the a7out listing
    int srcLine = 0;         // C source line for asm { } text, 0 for generated code
    std::vector<Segment> segments;
};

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

std::vector<Syllable> exprToSyllables(RccAsmParser::ExprContext *ctx) {
    std::vector<Syllable> result;
    for (auto *syl : ctx->syllable()) {
        char sign = 0;
        if (auto *s = syl->sign()) sign = s->PLUS() ? '+' : '-';
        auto *atom = syl->atom();
        if (atom->expr() != nullptr) lineFail("'(...)' grouping isn't part of the pdp7 dialect");
        if (atom->NUMBER()) {
            result.push_back({sign, SylKind::Number, atom->NUMBER()->getText()});
        } else {
            result.push_back({sign, SylKind::Symbol, atom->IDENT()->getText()});
        }
    }
    if (result.empty()) lineFail("empty expression");
    return result;
}

std::vector<Syllable> operandSyllables(RccAsmParser::OperandContext *ctx) {
    if (ctx->LBRACKET()) lineFail("'[...]' addressing isn't part of the pdp7 dialect (use 'i' for indirect)");
    return exprToSyllables(ctx->expr());
}

bool isSymbol(const Syllable &s, const std::string &name) { return s.kind == SylKind::Symbol && s.text == name; }

bool isMnemonicSyllable(const Syllable &s) { return s.kind == SylKind::Symbol && findMnemonic(s.text) != nullptr; }

// Splits an instruction's syllables into its mnemonics, the indirect bit and the address
// expression, checking each mnemonic against the first one's group.
void buildInstruction(Segment &seg, const std::vector<Syllable> &all) {
    std::vector<Syllable> syls;
    for (const auto &s : all) {
        if (!isSymbol(s, "i")) {
            syls.push_back(s);
            continue;
        }
        if (s.sign) lineFail("'i' can't be signed");
        if (seg.indirect) lineFail("'i' appears twice");
        seg.indirect = true;
    }
    const Mnemonic *first = findMnemonic(syls[0].text);
    Group group = first->group;
    std::vector<Syllable> address;
    for (size_t k = 0; k < syls.size(); ++k) {
        const Syllable &s = syls[k];
        const Mnemonic *m = isMnemonicSyllable(s) ? findMnemonic(s.text) : nullptr;
        if (m == nullptr) {
            address.push_back(s);
            continue;
        }
        if (s.sign) lineFail("instruction '" + s.text + "' can't be signed");
        if (m->group != group) {
            lineFail("'" + s.text + "' (" + groupName(m->group) + ") can't combine with '" + syls[0].text + "' (" +
                     groupName(group) + ")");
        }
        if (k > 0 && group != Group::Opr && group != Group::Eae) {
            lineFail("'" + s.text + "' can't combine with '" + syls[0].text + "'");
        }
        if (!address.empty()) {
            lineFail("'" + s.text + "' must come before the operand '" + address[0].text + "'");
        }
        for (const auto &prev : seg.micros) {
            if (prev.name == s.text) lineFail("'" + s.text + "' appears twice");
        }
        Micro micro{s.text, m, {}};
        if (m->param == Param::Count || m->param == Param::Adjust || m->param == Param::Raw ||
            m->param == Param::Negative) {
            while (k + 1 < syls.size() && !isMnemonicSyllable(syls[k + 1])) micro.param.push_back(syls[++k]);
        }
        seg.micros.push_back(micro);
    }
    if (seg.indirect && !first->indirectAllowed) {
        if (syls[0].text == "sys") lineFail("'sys' already has the indirect bit set; it can't take 'i'");
        lineFail("'" + syls[0].text + "' (" + groupName(group) + ") has no indirect form");
    }
    if (group == Group::Mref || group == Group::Law) {
        if (address.empty() && first->param == Param::Address) {
            lineFail("'" + syls[0].text + "' needs an address operand");
        }
    } else if (!address.empty()) {
        lineFail("unexpected operand '" + address[0].text + "' for '" + seg.micros.back().name + "'");
    }
    for (const auto &micro : seg.micros) {
        if (micro.m->param == Param::Count && micro.param.empty()) {
            lineFail("'" + micro.name + "' needs a step count 0-077");
        }
        if (micro.m->param == Param::Count && micro.param[0].sign == '-') {
            lineFail("'" + micro.name + "' step count can't be negative");
        }
        if (micro.m->param == Param::Adjust && !micro.param.empty() && micro.param[0].sign == 0) {
            lineFail("'" + micro.name + "' has a built-in step count; change it with +N or -N");
        }
    }
    if (group == Group::Opr) {
        // Handbook "Group 1 Operate Instructions": skips sensed with bit 8 set (spa sna szl skp)
        // can't combine with those sensed with it clear (sma sza snl).
        const Micro *rev = nullptr, *plain = nullptr;
        for (const auto &micro : seg.micros) {
            if (micro.m->param != Param::None) continue;
            if (micro.m->value & 01000) rev = &micro;
            else if (micro.m->value & 0700) plain = &micro;
        }
        if (rev && plain) {
            lineFail("'" + plain->name + "' can't combine with '" + rev->name +
                     "': they sense the skip conditions in opposite senses (bit 8)");
        }
    }
    if (group == Group::Eae) {
        const Micro *command = nullptr, *setupOnly = nullptr;
        for (const auto &micro : seg.micros) {
            uint32_t v = micro.m->value;
            if ((v & 0700) != 0 || micro.m->param == Param::Count) {
                if (command) lineFail("'" + micro.name + "' can't combine with '" + command->name + "'");
                command = &micro;
            } else if ((v & 07) != 0) {
                setupOnly = &micro;
            }
        }
        if (command && setupOnly) {
            lineFail("'" + setupOnly->name + "' works only with the EAE setup command; it can't combine with '" +
                     command->name + "'");
        }
    }
    seg.syllables = std::move(address);
}

// Fills `seg` from one statement's syllables: an instruction when the first one is a mnemonic,
// otherwise a data word.
void buildWord(Segment &seg, std::vector<Syllable> syls, Segment::Kind dataKind) {
    if (isMnemonicSyllable(syls[0]) && syls[0].sign == 0) {
        seg.kind = dataKind == Segment::Assign ? Segment::Assign : Segment::Instr;
        buildInstruction(seg, syls);
        return;
    }
    for (const auto &s : syls) {
        if (isSymbol(s, "i")) lineFail("'i' must follow an instruction");
        if (s.kind == SylKind::Symbol && isReserved(s.text)) {
            lineFail("'" + s.text + "' must come first on the line; it can't appear inside a data word");
        }
    }
    seg.kind = dataKind;
    seg.syllables = std::move(syls);
}

Segment buildSegment(RccAsmParser::LineContext *ctx) {
    Segment seg;
    for (auto *lbl : ctx->label()) {
        std::string name = lbl->IDENT()->getText();
        if (isReserved(name)) lineFail("'" + name + "' is an instruction name and can't be a label");
        seg.labels.push_back(name);
    }

    auto *stmt = ctx->statement();
    if (stmt == nullptr) {
        seg.kind = Segment::None;
        return seg;
    }
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        seg.lhs = assign->lhs->getText();
        if (isReserved(seg.lhs)) lineFail("'" + seg.lhs + "' is an instruction name and can't be redefined");
        buildWord(seg, exprToSyllables(assign->rhs), Segment::Assign);
        return seg;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        lineFail("'times' isn't part of the pdp7 dialect");
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) lineFail("internal: unhandled statement alternative");

    std::vector<Syllable> operands;
    for (auto *op : instr->operand()) {
        auto more = operandSyllables(op);
        operands.insert(operands.end(), more.begin(), more.end());
    }
    bool isIdent = instr->mnemonic->getType() == RccAsmParser::IDENT;

    // "__root NAME" marks NAME (an `@addr`-placed function or global) as a forced
    // `--gc-sections` root: see ObjSymbol::isRoot. It stores no word.
    if (isIdent && instr->mnemonic->getText() == "__root") {
        if (operands.size() != 1 || operands[0].kind != SylKind::Symbol || operands[0].sign != 0) {
            lineFail("__root takes exactly one bare symbol name");
        }
        seg.kind = Segment::Root;
        seg.rootSymbol = operands[0].text;
        return seg;
    }

    // "__line N" records (address, C line) for the debug map; it stores no word.
    if (isIdent && instr->mnemonic->getText() == "__line") {
        if (operands.size() != 1 || operands[0].kind != SylKind::Number || operands[0].sign != 0) {
            lineFail("__line takes exactly one bare non-negative number");
        }
        seg.kind = Segment::DebugLine;
        seg.debugLine = std::stoi(operands[0].text);
        return seg;
    }

    if (instr->operand().size() > 1) lineFail("pdp7 instructions take no comma-separated operands");
    std::vector<Syllable> syls;
    syls.push_back({0, isIdent ? SylKind::Symbol : SylKind::Number, instr->mnemonic->getText()});
    syls.insert(syls.end(), operands.begin(), operands.end());
    buildWord(seg, std::move(syls), Segment::Data);
    return seg;
}

// Throws on the first syntax error, unlike the default ANTLR listener which only prints to
// stderr and keeps going.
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
        if (auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(lineCtx->statement())) {
            if (instr->mnemonic->getText() == "__asmline") continue;
        }
        Line line;
        antlr4::Token *start = lineCtx->getStart();
        antlr4::Token *stop = lineCtx->NEWLINE()->getSymbol();
        line.sourceText = text.substr(start->getStartIndex(), stop->getStartIndex() - start->getStartIndex());
        size_t phys = start->getLine();
        line.srcLine = phys < srcLines.size() ? srcLines[phys] : 0;

        std::string shown = line.sourceText;
        while (!shown.empty() && (shown.back() == ' ' || shown.back() == '\t')) shown.pop_back();
        size_t lead = shown.find_first_not_of(" \t");
        shown = lead == std::string::npos ? "" : shown.substr(lead);
        try {
            Segment seg = buildSegment(lineCtx);
            if (seg.kind != Segment::None || !seg.labels.empty()) line.segments.push_back(std::move(seg));
        } catch (const LineError &e) {
            fail(withSourceLine(line.srcLine, shown, e.msg));
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

// --- Two-pass assembly ----------------------------------------------------

// A combine-into-mem_[wordOffset] fixup the linker still needs to apply, for a symbol undefined
// in this file. `op` is '+' or '-', applied when the symbol's resolved value is combined into the
// word (which was computed treating the external syllable as 0).
struct Relocation {
    uint32_t wordOffset;
    std::string symbolName;
    char op;
};

using PendingRelocs = std::vector<std::pair<char, std::string>>;

class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {
        for (const auto &[name, value] : systemCallSymbols()) symbols_[name] = value;
        symbols_["."] = BASE;
        // An object file's text starts at word 0 and the linker places it, so in object mode `..`
        // carries the RELATIVE marker too: `. = ..+N` (`@addr` placement) then keeps the marker
        // and every reference to a symbol placed that way is relocated with the object.
        symbols_[".."] = allowExternal_ ? RELATIVE : kPdp7BaseAddress;
    }

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        for (const auto &line : lines) processLineChecked(line);
        symbols_["."] = BASE;
        stage_ = 2;
        for (const auto &line : lines) processLineChecked(line);
    }

    const std::vector<std::optional<uint32_t>> &mem() const { return mem_; }
    const std::vector<std::string> &mline() const { return mline_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    const std::unordered_set<std::string> &rootSymbols() const { return rootSymbols_; }
    // (address, source line) pairs from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }
    uint32_t base() const { return symbols_.at("..") & MASK18; }

   private:
    void processLineChecked(const Line &line) {
        try {
            processLine(line);
        } catch (const LineError &e) {
            std::string shown = line.sourceText;
            while (!shown.empty() && (shown.back() == ' ' || shown.back() == '\t')) shown.pop_back();
            size_t lead = shown.find_first_not_of(" \t");
            shown = lead == std::string::npos ? "" : shown.substr(lead);
            fail(withSourceLine(line.srcLine, shown, e.msg));
        }
    }

    void processLine(const Line &line) {
        bool lineConsumed = false;
        for (const auto &seg : line.segments) {
            for (const auto &lbl : seg.labels) setLabel(lbl, symbols_["."]);
            if (seg.kind == Segment::Assign) {
                symbols_[seg.lhs] = seg.micros.empty() ? evalExpr(seg.syllables, nullptr) : encode(seg, nullptr);
            } else if (seg.kind == Segment::Root) {
                if (stage_ == 2) rootSymbols_.insert(seg.rootSymbol);
            } else if (seg.kind == Segment::DebugLine) {
                // Attributes the address the next word lands at to a source line; stores nothing.
                if (stage_ == 2) debugLines_.push_back({resolveLocation(), seg.debugLine});
            } else if (seg.kind == Segment::Data || seg.kind == Segment::Instr) {
                PendingRelocs pending;
                uint32_t word = seg.kind == Segment::Data ? evalData(seg.syllables, &pending) : encode(seg, &pending);
                if (stage_ == 2) {
                    // A RELATIVE word embeds an address relative to this object's own `..` (0 in
                    // object mode); the linker adds the object's final base through a relocation
                    // against the pseudo-symbol "..".
                    bool needsBaseShift = allowExternal_ && (word & RELATIVE);
                    uint32_t idx = storeWord(line.sourceText, lineConsumed, word);
                    if (needsBaseShift) relocations_.push_back({idx, "..", '+'});
                    for (const auto &[op, name] : pending) relocations_.push_back({idx, name, op});
                }
                symbols_["."] = symbols_["."] + 1;
            }
        }
    }

    void setLabel(const std::string &name, uint32_t loc) {
        if (stage_ == 1 && labels_.count(name)) lineFail("label '" + name + "' is defined twice");
        symbols_[name] = loc;
        labels_[name] = loc;
    }

    // `pending`, if given, collects (op, symbolName) for each syllable that names a symbol left
    // for the linker; without it such a syllable is an error.
    uint32_t evalExpr(const std::vector<Syllable> &syls, PendingRelocs *pending) {
        uint32_t word = 0, flags = 0;
        for (const auto &syl : syls) {
            char op = syl.sign ? syl.sign : '|';
            bool wasExternal = false;
            uint32_t value = resolveSyllable(syl, &wasExternal);
            if (wasExternal) {
                if (pending == nullptr) lineFail("external symbol '" + syl.text + "' can't be used here");
                // The linker adds an OR-combined address: the same as OR while the address bits it
                // lands in are still zero, and it keeps a later `+N` working.
                if (op == '|' && (word & kAddressMask) != 0) {
                    lineFail("external symbol '" + syl.text + "' can't be OR-combined into a nonzero address");
                }
                pending->push_back({op == '-' ? '-' : '+', syl.text});
            }
            uint32_t vFlags = value & RELATIVE;
            value &= MASK18;
            if (op == '+') {
                word += value;
                flags |= vFlags;
            } else if (op == '-') {
                word -= value;
                if (flags & RELATIVE) {
                    if (vFlags & RELATIVE) flags &= ~RELATIVE;
                } else if (vFlags & RELATIVE) {
                    lineFail("absolute value minus relative");
                }
            } else {
                word |= value;
                flags |= vFlags;
            }
            word &= MASK18;
        }
        return word | flags;
    }

    // A data word that starts with an unknown name followed by more syllables is a mistyped
    // instruction; in a whole program, so is any unknown leading name.
    uint32_t evalData(const std::vector<Syllable> &syls, PendingRelocs *pending) {
        const Syllable &first = syls[0];
        if (stage_ == 2 && first.kind == SylKind::Symbol && symbols_.find(first.text) == symbols_.end() &&
            (!allowExternal_ || (syls.size() > 1 && syls[1].sign == 0))) {
            lineFail("unknown instruction '" + first.text + "'");
        }
        return evalExpr(syls, pending);
    }

    // Evaluates a parameter syllable list and checks it against [lo, hi] in stage 2 (stage 1 may
    // still see forward references as 0).
    uint32_t ranged(const Micro &micro, uint32_t lo, uint32_t hi, const char *what) {
        uint32_t v = evalExpr(micro.param, nullptr);
        if (v & RELATIVE) lineFail("'" + micro.name + "' " + what + " can't be an address");
        if (stage_ == 2 && (v < lo || v > hi)) {
            std::ostringstream msg;
            msg << "'" << micro.name << "' " << what << " 0" << std::oct << v << " is out of range (0" << lo << "-0"
                << hi << ")";
            lineFail(msg.str());
        }
        return v;
    }

    uint32_t encode(const Segment &seg, PendingRelocs *pending) {
        uint32_t word = 0;
        const Micro &first = seg.micros[0];
        for (const auto &micro : seg.micros) {
            word |= micro.m->value;
            switch (micro.m->param) {
                case Param::None:
                case Param::Address:
                case Param::OptionalAddress:
                    break;
                case Param::Count:
                    word |= ranged(micro, 0, 077, "step count");
                    break;
                case Param::Adjust:
                    if (!micro.param.empty()) {
                        uint32_t v = evalExpr(micro.param, nullptr);
                        if (v & RELATIVE) lineFail("'" + micro.name + "' step count can't be an address");
                        long delta = (v & 0400000) ? static_cast<long>(v) - 01000000 : static_cast<long>(v);
                        long count = static_cast<long>(micro.m->value & 077) + delta;
                        if (stage_ == 2 && (count < 0 || count > 077)) {
                            std::ostringstream msg;
                            msg << "'" << micro.name << "' step count " << count << " is out of range (0-63)";
                            lineFail(msg.str());
                        }
                        word = (word & ~077u) | (static_cast<uint32_t>(count) & 077);
                    }
                    break;
                case Param::Raw:
                    if (!micro.param.empty()) {
                        uint32_t hi = micro.m->group == Group::Opr ? 017777 : 037777;
                        word |= ranged(micro, 0, hi, "field");
                    }
                    break;
                case Param::Negative:
                    if (!micro.param.empty()) {
                        uint32_t v = evalExpr(micro.param, nullptr);
                        if (stage_ == 2 && (v & RELATIVE || v < 0760000)) {
                            lineFail("'lam' loads a negative number -1 to -8192; use 'law' for a positive one");
                        }
                        word = v & MASK18;
                    }
                    break;
            }
        }
        if (seg.indirect) word |= kIndirectBit;
        if (first.m->group == Group::Opr) checkOperate(word);
        if (first.m->group == Group::Eae && (word & 0700) == 0200) {
            lineFail("EAE command 2 (bits 9-11 = 010) is unused");
        }
        if (!seg.syllables.empty()) {
            uint32_t addr = evalExpr(seg.syllables, pending);
            if (stage_ == 2 && (addr & MASK18) > kAddressMask) {
                std::ostringstream msg;
                msg << "address 0" << std::oct << (addr & MASK18) << " is outside the 13-bit address field (0-017777)";
                if (first.name == "law") msg << "; use 'lam -N' for a negative number";
                lineFail(msg.str());
            }
            word |= addr;
        }
        return word;
    }

    // The handbook's operate-group restrictions on what may share one instruction word.
    void checkOperate(uint32_t word) {
        if ((word & 030) == 030) lineFail("'ral' and 'rar' can't combine");
        if ((word & 030) != 0 && (word & 07) != 0) {
            lineFail("a rotate (ral, rar) can't combine with oas, cml or cma");
        }
        if ((word & 02000) != 0 && (word & 014007) != 0) {
            lineFail("a two-place rotate (rtl, rtr) can't combine with cla, cll, oas, cma or cml");
        }
    }

    // `wasExternal` is set when `syl` names a symbol undefined in this file that the linker will
    // supply (object mode only).
    uint32_t resolveSyllable(const Syllable &syl, bool *wasExternal) {
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        if (syl.text == "i") lineFail("'i' must follow an instruction");
        auto it = symbols_.find(syl.text);
        if (it != symbols_.end()) return it->second;
        if (stage_ == 2) {
            if (allowExternal_) {
                *wasExternal = true;
                return 0;
            }
            lineFail("undefined symbol '" + syl.text + "'");
        }
        return 0;
    }

    static uint32_t parseNumber(const std::string &t) {
        unsigned long long v = 0;
        auto tooBig = [&]() { lineFail("number '" + t + "' doesn't fit an 18-bit word"); };
        if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
            for (size_t k = 2; k < t.size(); ++k) {
                char c = t[k];
                int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : c - 'A' + 10;
                v = v * 16 + static_cast<unsigned>(d);
                if (v > MASK18) tooBig();
            }
        } else if (t.size() > 1 && t[0] == '0') {
            for (char c : t) {
                if (c > '7') lineFail("'" + t + "' isn't a valid octal number");
                v = v * 8 + static_cast<unsigned>(c - '0');
                if (v > MASK18) tooBig();
            }
        } else {
            for (char c : t) {
                v = v * 10 + static_cast<unsigned>(c - '0');
                if (v > MASK18) tooBig();
            }
        }
        return static_cast<uint32_t>(v);
    }

    // Checks the same invariant Pdp7LinkerFactory.cpp's checkAddressSafe does, for the
    // whole-program path where `..` is final and no linker patch step runs. `addrPart` is the
    // low 13 bits, so opcode bits above them ride through untouched.
    void checkAddressSafe(uint32_t addrPart) {
        if (addrPart >= kAddressFieldLimit) {
            std::ostringstream msg;
            msg << "address " << addrPart << " (0" << std::oct << addrPart
                << " octal) is past the pdp7's 8192-word (020000 octal) direct-addressing field limit - "
                   "program too large";
            lineFail(msg.str());
        }
        if (addrPart >= kStackSafeLimit) {
            std::ostringstream msg;
            msg << "address " << addrPart << " (0" << std::oct << addrPart << " octal) is within " << std::dec
                << kStackReserve
                << " words of the pdp7's 8192-word address space top, too close to where the runtime "
                   "call stack (starting at 8191, growing downward with no bounds check) will reach - "
                   "program too large";
            lineFail(msg.str());
        }
    }

    // The current `.` as a final word address.
    uint32_t resolveLocation() const {
        long location = static_cast<long>(symbols_.at("."));
        if (location & RELATIVE) {
            location &= MASK18;
            location += static_cast<long>(symbols_.at("..")) & MASK18;
        }
        return static_cast<uint32_t>(location);
    }

    uint32_t storeWord(const std::string &sourceText, bool &lineConsumed, uint32_t word) {
        long location = static_cast<long>(resolveLocation());
        if (word & RELATIVE) {
            word &= MASK18;
            if (!allowExternal_) checkAddressSafe((word & (kAddressFieldLimit - 1)) + (symbols_[".."] & MASK18));
            word = (word + (symbols_[".."] & MASK18)) & MASK18;
        }
        if (location < 0) lineFail("location below base");

        size_t idx = static_cast<size_t>(location);
        if (mem_.size() <= idx) {
            mem_.resize(idx + 1);
            mline_.resize(idx + 1);
        }
        mem_[idx] = word;
        mline_[idx] = lineConsumed ? "" : sourceText;
        lineConsumed = true;
        return static_cast<uint32_t>(idx);
    }

    std::unordered_map<std::string, uint32_t> symbols_;
    std::unordered_map<std::string, uint32_t> labels_;  // for the List label table only
    std::vector<std::optional<uint32_t>> mem_;
    std::vector<std::string> mline_;
    std::vector<Relocation> relocations_;
    std::unordered_set<std::string> rootSymbols_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    bool allowExternal_;
    int stage_ = 1;
};

// --- Output formats -----------------------------------------------------

std::string writeA7Out(const Assembler &a) {
    std::ostringstream out;
    char buf[64];
    const auto &mem = a.mem();
    const auto &mline = a.mline();
    for (size_t i = 0; i < mem.size(); ++i) {
        if (!mem[i]) continue;
        std::snprintf(buf, sizeof(buf), "%06o: %06o\t", static_cast<unsigned>(i), *mem[i]);
        out << buf << mline[i] << "\n";
    }
    return out.str();
}

std::string writeList(const Assembler &a) {
    std::ostringstream out;
    out << "\nLabels:\n";
    std::vector<std::string> names;
    for (const auto &kv : a.labels()) names.push_back(kv.first);
    std::sort(names.begin(), names.end());
    char buf[64];
    for (const auto &name : names) {
        uint32_t addr = a.labels().at(name);
        const char *flags = (addr & RELATIVE) ? "r" : "";
        if (addr & RELATIVE) {
            addr &= MASK18;
            addr += a.base();
        }
        std::snprintf(buf, sizeof(buf), " %#06o %s", addr & MASK18, flags);
        out << name << std::string(name.size() < 8 ? 8 - name.size() : 0, ' ') << buf << "\n";
    }
    return out.str();
}

// Plain-text FILE/SYM/LINE debug map (see Pdp7Assembler.h's own comment on
// assemblePdp7DebugMap() for why `symbols` is an exact list, not a prefix
// guess over `a.labels()`). LINE records come out of `debugLines_` already
// in address order (see its own comment), so no sort is needed there; SYM
// records are sorted by name for determinism, the same way writeList()
// above sorts its own label dump.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                           const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        if (addr & RELATIVE) {
            addr &= MASK18;
            addr += a.base();
        }
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "FN_"/"G_" - see label()
        out << "SYM " << (addr & MASK18) << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

// `Ptr`/`Rim`: 3 bytes per 18-bit word (6 bits each, high bit set),
// covering only memory from `..` (the relocation base) upward - an
// address below that is absent from the binary even though it shows
// in an `a7out` listing. Load-bearing for the placement feature
// (`. = ..+N`).
std::string writePtrOrRim(const Assembler &a, bool rim) {
    std::ostringstream out;
    uint32_t base = a.base();
    const auto &mem = a.mem();
    for (size_t loc = base; loc < mem.size(); ++loc) {
        uint32_t w = mem[loc] ? *mem[loc] : 0;
        out.put(static_cast<char>(((w >> 12) & 077) | 0200));
        out.put(static_cast<char>(((w >> 6) & 077) | 0200));
        out.put(static_cast<char>((w & 077) | 0200));
    }
    if (rim) {
        uint32_t finalWord = (0600000 | base) & MASK18;
        out.put(static_cast<char>(((finalWord >> 12) & 077) | 0200));
        out.put(static_cast<char>(((finalWord >> 6) & 077) | 0200));
        out.put(static_cast<char>((finalWord & 077) | 0200 | 0100));
    }
    return out.str();
}

// COFF: same "only memory from `..` upward" coverage as Ptr/Rim,
// packed 3 bytes per 18-bit word (a plain byte-oriented section, not
// a tape image).

// Builds the format-neutral ObjectFile a completed object-mode
// Assembler produced - shared by `writeCoff()` (serializes it to COFF
// bytes) and `assemblePdp7Object()` (returns it directly). Every word
// is packed into 3 raw `.textBytes` bytes, big-endian; see
// Pdp7LinkerFactory.cpp's `makePdp7Linker()` for how GenericLinker
// treats every 3 of these bytes as one pdp7 word.
ObjectFile buildObjectFile(const Assembler &a) {
    uint32_t base = a.base();
    const auto &mem = a.mem();
    ObjectFile obj;
    obj.machineType = kPdp7CoffMachine;
    obj.unitBits = 18;
    obj.base = base;
    for (size_t loc = base; loc < mem.size(); ++loc) {
        uint32_t w = (mem[loc] ? *mem[loc] : 0) & MASK18;
        obj.textBytes.push_back(static_cast<uint8_t>((w >> 16) & 0xFF));
        obj.textBytes.push_back(static_cast<uint8_t>((w >> 8) & 0xFF));
        obj.textBytes.push_back(static_cast<uint8_t>(w & 0xFF));
    }

    const auto &roots = a.rootSymbols();
    for (const auto &kv : a.labels()) {
        uint32_t addr = kv.second;
        if (addr & RELATIVE) addr = (addr & MASK18) + base;
        if (addr < base) continue;  // not part of the emitted .text section
        obj.symbols.push_back({kv.first, (addr - base) * 3, /*isDefined=*/true, /*isData=*/false,
                                /*isBss=*/false, /*isRoot=*/roots.count(kv.first) != 0});
    }
    std::sort(obj.symbols.begin(), obj.symbols.end(),
              [](const ObjSymbol &x, const ObjSymbol &y) { return x.name < y.name; });

    // Every relocation's target symbol needs a symbol-table entry too
    // (the writer resolves relocations to symbols by index) - add one,
    // undefined, for any name that isn't already a real local label.
    std::unordered_map<std::string, bool> known;
    for (const auto &s : obj.symbols) known[s.name] = true;
    for (const auto &r : a.relocations()) {
        if (!known.count(r.symbolName)) {
            obj.symbols.push_back({r.symbolName, 0, /*isDefined=*/false});
            known[r.symbolName] = true;
        }
        uint16_t type = r.op == '+' ? kPdp7RelocAdd : (r.op == '-' ? kPdp7RelocSub : kPdp7RelocOr);
        obj.relocations.push_back({r.wordOffset * 3, r.symbolName, type});
    }
    return obj;
}

std::string writeCoff(const Assembler &a) { return CoffFormatWriter().write(buildObjectFile(a)); }

}  // namespace

std::string assemblePdp7(const std::string &asmText, Pdp7OutputFormat format, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);

    switch (format) {
        case Pdp7OutputFormat::A7Out:
            return writeA7Out(assembler);
        case Pdp7OutputFormat::List:
            return writeList(assembler);
        case Pdp7OutputFormat::Ptr:
            return writePtrOrRim(assembler, /*rim=*/false);
        case Pdp7OutputFormat::Rim:
            return writePtrOrRim(assembler, /*rim=*/true);
        case Pdp7OutputFormat::Coff:
            return writeCoff(assembler);
    }
    fail("unknown output format");
}

std::string assemblePdp7DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assemblePdp7Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
