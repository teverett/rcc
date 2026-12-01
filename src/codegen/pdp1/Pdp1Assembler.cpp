#include "Pdp1Assembler.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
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
#include "fileformat/Pdp7TapePacking.h"

namespace rcc {

namespace {

constexpr uint32_t MASK18 = 0777777;
constexpr uint32_t kIndirectBit = 010000;
constexpr uint32_t kAddressMask = 07777;

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("Pdp1Assembler: " + msg); }

// Error raised while handling one source line; the caller adds the line's location.
struct LineError {
    std::string msg;
};
[[noreturn]] void lineFail(const std::string &msg) { throw LineError{msg}; }

// The instruction set of the DEC PDP-1 Handbook (F-15D, 1963), see tests/isa/pdp1.txt.
//
// Mref: memory reference, `op Y` or `op i Y` (Y is a 12-bit address).
// Law: `law N` / `law i N` (AC = N or -N).
// Skip / Opr: microinstruction groups whose members OR together.
// Shift: one rotate or shift with a count of 1-9 (count n sets the low n bits).
// Iot: in-out transfer; `i` selects the in-out wait.
enum class Group { Mref, Law, Skip, Opr, Shift, Iot };

// What follows the mnemonic inside its group.
enum class Param {
    None,
    Address,          // required 12-bit address expression
    OptionalAddress,  // cal: the address part is ignored by the hardware
    Flag,             // program flag 1-6, or 7 for all
    Switch,           // sense switch 1-6, or 7 for all (stored as s<<3)
    Count,            // shift count 1-9
    Raw,              // optional raw 12-bit address field (skp, opr, sft, iot)
    Control,          // optional IOT control bits 6-11 (a multiple of 0100)
};

struct Mnemonic {
    uint32_t value;
    Group group;
    Param param;
    bool indirectAllowed;
};

const std::unordered_map<std::string, Mnemonic> &mnemonics() {
    static const std::unordered_map<std::string, Mnemonic> table = {
        {"and", {0020000, Group::Mref, Param::Address, true}},
        {"ior", {0040000, Group::Mref, Param::Address, true}},
        {"xor", {0060000, Group::Mref, Param::Address, true}},
        {"xct", {0100000, Group::Mref, Param::Address, true}},
        {"cal", {0160000, Group::Mref, Param::OptionalAddress, false}},
        {"jda", {0170000, Group::Mref, Param::Address, false}},
        {"lac", {0200000, Group::Mref, Param::Address, true}},
        {"lio", {0220000, Group::Mref, Param::Address, true}},
        {"dac", {0240000, Group::Mref, Param::Address, true}},
        {"dap", {0260000, Group::Mref, Param::Address, true}},
        {"dip", {0300000, Group::Mref, Param::Address, true}},
        {"dio", {0320000, Group::Mref, Param::Address, true}},
        {"dzm", {0340000, Group::Mref, Param::Address, true}},
        {"add", {0400000, Group::Mref, Param::Address, true}},
        {"sub", {0420000, Group::Mref, Param::Address, true}},
        {"idx", {0440000, Group::Mref, Param::Address, true}},
        {"isp", {0460000, Group::Mref, Param::Address, true}},
        {"sad", {0500000, Group::Mref, Param::Address, true}},
        {"sas", {0520000, Group::Mref, Param::Address, true}},
        {"mul", {0540000, Group::Mref, Param::Address, true}},
        {"mus", {0540000, Group::Mref, Param::Address, true}},
        {"div", {0560000, Group::Mref, Param::Address, true}},
        {"dis", {0560000, Group::Mref, Param::Address, true}},
        {"jmp", {0600000, Group::Mref, Param::Address, true}},
        {"jsp", {0620000, Group::Mref, Param::Address, true}},

        {"law", {0700000, Group::Law, Param::Address, true}},

        {"skp", {0640000, Group::Skip, Param::Raw, true}},
        {"szf", {0640000, Group::Skip, Param::Flag, true}},
        {"szs", {0640000, Group::Skip, Param::Switch, true}},
        {"sza", {0640100, Group::Skip, Param::None, true}},
        {"spa", {0640200, Group::Skip, Param::None, true}},
        {"sma", {0640400, Group::Skip, Param::None, true}},
        {"szo", {0641000, Group::Skip, Param::None, true}},
        {"spi", {0642000, Group::Skip, Param::None, true}},

        {"sft", {0660000, Group::Shift, Param::Raw, false}},
        {"ral", {0661000, Group::Shift, Param::Count, false}},
        {"ril", {0662000, Group::Shift, Param::Count, false}},
        {"rcl", {0663000, Group::Shift, Param::Count, false}},
        {"sal", {0665000, Group::Shift, Param::Count, false}},
        {"sil", {0666000, Group::Shift, Param::Count, false}},
        {"scl", {0667000, Group::Shift, Param::Count, false}},
        {"rar", {0671000, Group::Shift, Param::Count, false}},
        {"rir", {0672000, Group::Shift, Param::Count, false}},
        {"rcr", {0673000, Group::Shift, Param::Count, false}},
        {"sar", {0675000, Group::Shift, Param::Count, false}},
        {"sir", {0676000, Group::Shift, Param::Count, false}},
        {"scr", {0677000, Group::Shift, Param::Count, false}},

        {"iot", {0720000, Group::Iot, Param::Raw, true}},
        {"rpa", {0720001, Group::Iot, Param::Control, true}},
        {"rpb", {0720002, Group::Iot, Param::Control, true}},
        {"tyo", {0720003, Group::Iot, Param::Control, true}},
        {"tyi", {0720004, Group::Iot, Param::Control, true}},
        {"ppa", {0720005, Group::Iot, Param::Control, true}},
        {"ppb", {0720006, Group::Iot, Param::Control, true}},
        {"dpy", {0720007, Group::Iot, Param::Control, true}},
        {"rrb", {0720030, Group::Iot, Param::Control, true}},
        {"cks", {0720033, Group::Iot, Param::Control, true}},
        {"lsm", {0720054, Group::Iot, Param::Control, true}},
        {"esm", {0720055, Group::Iot, Param::Control, true}},
        {"cbs", {0720056, Group::Iot, Param::Control, true}},
        {"lem", {0720074, Group::Iot, Param::Control, true}},
        {"eem", {0724074, Group::Iot, Param::Control, true}},

        {"opr", {0760000, Group::Opr, Param::Raw, false}},
        {"nop", {0760000, Group::Opr, Param::None, false}},
        {"clf", {0760000, Group::Opr, Param::Flag, false}},
        {"stf", {0760010, Group::Opr, Param::Flag, false}},
        {"lap", {0760100, Group::Opr, Param::None, false}},
        {"cla", {0760200, Group::Opr, Param::None, false}},
        {"hlt", {0760400, Group::Opr, Param::None, false}},
        {"cma", {0761000, Group::Opr, Param::None, false}},
        {"lat", {0762200, Group::Opr, Param::None, false}},
        {"cli", {0764000, Group::Opr, Param::None, false}},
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
        case Group::Skip:
            return "skip group";
        case Group::Opr:
            return "operate group";
        case Group::Shift:
            return "shift group";
        case Group::Iot:
            return "in-out transfer group";
    }
    return "?";
}

enum class SylKind { Number, Symbol };
struct Syllable {
    char sign = 0;
    SylKind kind;
    std::string text;
};

// One microinstruction of an instruction word: a mnemonic and the parameter syllable it took.
struct Micro {
    std::string name;
    const Mnemonic *m;
    std::optional<Syllable> param;
};

struct Segment {
    std::vector<std::string> labels;
    enum Kind { None, Assign, Data, Instr, DebugLine } kind = None;
    std::string lhs;
    std::vector<Syllable> syllables;  // Assign/Data value; Instr address expression
    std::vector<Micro> micros;         // Instr only
    bool indirect = false;             // Instr only
    int debugLine = 0;
};

struct Line {
    std::string sourceText;
    int srcLine = 0;  // C source line for asm { } text, 0 for generated code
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
        if (atom->expr() != nullptr) lineFail("'(...)' grouping isn't part of the pdp1 dialect");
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
    if (ctx->LBRACKET()) lineFail("'[...]' addressing isn't part of the pdp1 dialect (use 'i' for indirect)");
    return exprToSyllables(ctx->expr());
}

bool isSymbol(const Syllable &s, const std::string &name) {
    return s.kind == SylKind::Symbol && s.text == name;
}

// Splits an instruction line's syllables into its microinstructions, the indirect bit and the
// address expression, checking that every mnemonic belongs to the first one's group.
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
        const Mnemonic *m = s.kind == SylKind::Symbol ? findMnemonic(s.text) : nullptr;
        if (m == nullptr) {
            address.push_back(s);
            continue;
        }
        if (m->group != group) {
            lineFail("'" + s.text + "' (" + groupName(m->group) + ") can't combine with '" + syls[0].text + "' (" +
                     groupName(group) + ")");
        }
        if (s.sign) lineFail("instruction '" + s.text + "' can't be signed");
        if (k > 0 && group != Group::Skip && group != Group::Opr) {
            lineFail("'" + s.text + "' can't combine with '" + syls[0].text + "'");
        }
        for (const auto &prev : seg.micros) {
            if (prev.name == s.text) lineFail("'" + s.text + "' appears twice");
            if (prev.m->param == Param::Flag && m->param == Param::Flag) {
                lineFail("'" + s.text + "' can't combine with '" + prev.name + "': both use the program flag field");
            }
        }
        Micro micro{s.text, m, std::nullopt};
        bool wantsParam = m->param == Param::Flag || m->param == Param::Switch || m->param == Param::Count ||
                          m->param == Param::Raw || m->param == Param::Control;
        if (wantsParam && k + 1 < syls.size() && !isReserved(syls[k + 1].text)) {
            micro.param = syls[k + 1];
            ++k;
        }
        seg.micros.push_back(micro);
    }
    if (seg.indirect && !first->indirectAllowed) {
        if (syls[0].text == "cal") lineFail("'cal' requires the indirect bit to be zero ('cal i' is 'jda')");
        if (syls[0].text == "jda") lineFail("'jda' already has the indirect bit set; it can't take 'i'");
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
        bool required = micro.m->param == Param::Flag || micro.m->param == Param::Switch ||
                        micro.m->param == Param::Count;
        if (required && !micro.param) {
            const char *what = micro.m->param == Param::Count     ? "a shift count 1-9"
                               : micro.m->param == Param::Switch ? "a sense switch number 1-7"
                                                                 : "a program flag number 1-7";
            lineFail("'" + micro.name + "' needs " + what);
        }
        if (micro.param && micro.param->sign) {
            lineFail("'" + micro.name + "' operand can't be signed");
        }
    }
    seg.syllables = std::move(address);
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
        seg.kind = Segment::Assign;
        seg.lhs = assign->lhs->getText();
        if (isReserved(seg.lhs)) lineFail("'" + seg.lhs + "' is an instruction name and can't be redefined");
        seg.syllables = exprToSyllables(assign->rhs);
        return seg;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) {
        lineFail("'times' isn't part of the pdp1 dialect");
    }
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) lineFail("internal: unhandled statement alternative");

    // "__line N" records (address, C line) for the debug map; it stores no word.
    if (instr->mnemonic->getType() == RccAsmParser::IDENT && instr->mnemonic->getText() == "__line") {
        std::vector<Syllable> syls;
        for (auto *op : instr->operand()) {
            auto more = operandSyllables(op);
            syls.insert(syls.end(), more.begin(), more.end());
        }
        if (syls.size() != 1 || syls[0].kind != SylKind::Number || syls[0].sign != 0) {
            lineFail("__line takes exactly one bare non-negative number");
        }
        seg.kind = Segment::DebugLine;
        seg.debugLine = std::stoi(syls[0].text);
        return seg;
    }

    if (instr->operand().size() > 1) {
        lineFail("pdp1 instructions take no comma-separated operands");
    }
    std::vector<Syllable> syls;
    SylKind mnemonicKind = (instr->mnemonic->getType() == RccAsmParser::NUMBER) ? SylKind::Number : SylKind::Symbol;
    syls.push_back({0, mnemonicKind, instr->mnemonic->getText()});
    for (auto *op : instr->operand()) {
        auto more = operandSyllables(op);
        syls.insert(syls.end(), more.begin(), more.end());
    }

    if (mnemonicKind == SylKind::Symbol && findMnemonic(syls[0].text) != nullptr) {
        seg.kind = Segment::Instr;
        buildInstruction(seg, syls);
        return seg;
    }
    if (isSymbol(syls[0], "i")) lineFail("'i' must follow an instruction");
    for (const auto &s : syls) {
        if (s.kind == SylKind::Symbol && isReserved(s.text)) {
            lineFail("'" + s.text + "' must come first on the line; it can't appear inside a data word");
        }
    }
    seg.kind = Segment::Data;
    seg.syllables = std::move(syls);
    return seg;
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
        auto *stmt = lineCtx->statement();
        if (auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt)) {
            if (instr->mnemonic->getText() == "__asmline") continue;
        }
        Line line;
        antlr4::Token *start = lineCtx->getStart();
        antlr4::Token *stop = lineCtx->NEWLINE()->getSymbol();
        line.sourceText = text.substr(start->getStartIndex(), stop->getStartIndex() - start->getStartIndex());
        while (!line.sourceText.empty() && (line.sourceText.back() == ' ' || line.sourceText.back() == '\t')) {
            line.sourceText.pop_back();
        }
        size_t phys = start->getLine();
        line.srcLine = phys < srcLines.size() ? srcLines[phys] : 0;

        try {
            Segment seg = buildSegment(lineCtx);
            if (seg.kind != Segment::None || !seg.labels.empty()) line.segments.push_back(std::move(seg));
        } catch (const LineError &e) {
            fail(withSourceLine(line.srcLine, line.sourceText, e.msg));
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

class Assembler {
   public:
    Assembler() {
        symbols_["."] = kPdp1BaseAddress;
        symbols_[".."] = kPdp1BaseAddress;
    }

    void run(const std::vector<Line> &lines) {
        stage_ = 1;
        for (const auto &line : lines) processLineChecked(line);
        symbols_["."] = kPdp1BaseAddress;
        stage_ = 2;
        for (const auto &line : lines) processLineChecked(line);
    }

    const std::vector<std::optional<uint32_t>> &mem() const { return mem_; }
    const std::vector<std::string> &mline() const { return mline_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    uint32_t base() const { return kPdp1BaseAddress; }
    // (address, source line) pairs from every "__line N" pseudo-op, in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void processLineChecked(const Line &line) {
        try {
            processLine(line);
        } catch (const LineError &e) {
            fail(withSourceLine(line.srcLine, line.sourceText, e.msg));
        }
    }

    void processLine(const Line &line) {
        bool lineConsumed = false;
        for (const auto &seg : line.segments) {
            for (const auto &lbl : seg.labels) setLabel(lbl, symbols_["."]);
            if (seg.kind == Segment::Assign) {
                symbols_[seg.lhs] = evalExpr(seg.syllables);
            } else if (seg.kind == Segment::DebugLine) {
                if (stage_ == 2) debugLines_.push_back({symbols_.at("."), seg.debugLine});
            } else if (seg.kind == Segment::Data || seg.kind == Segment::Instr) {
                uint32_t word = seg.kind == Segment::Data ? evalData(seg.syllables) : encode(seg);
                if (stage_ == 2) storeWord(line.sourceText, lineConsumed, word);
                symbols_["."] = symbols_["."] + 1;
            }
        }
    }

    void setLabel(const std::string &name, uint32_t loc) {
        symbols_[name] = loc;
        labels_[name] = loc;
    }

    uint32_t evalExpr(const std::vector<Syllable> &syls) {
        uint32_t word = 0;
        for (const auto &syl : syls) {
            uint32_t value = resolveSyllable(syl);
            if (syl.sign == '+') {
                word += value;
            } else if (syl.sign == '-') {
                word -= value;
            } else {
                word |= value;
            }
            word &= MASK18;
        }
        return word;
    }

    uint32_t evalData(const std::vector<Syllable> &syls) {
        if (stage_ == 2 && syls[0].kind == SylKind::Symbol && symbols_.find(syls[0].text) == symbols_.end()) {
            lineFail("unknown instruction '" + syls[0].text + "'");
        }
        return evalExpr(syls);
    }

    // Checks a value against [lo, hi] in stage 2 (stage 1 may still see forward references as 0).
    uint32_t ranged(const Micro &micro, uint32_t lo, uint32_t hi, const char *what) {
        uint32_t v = evalExpr({*micro.param});
        if (stage_ == 2 && (v < lo || v > hi)) {
            std::ostringstream msg;
            msg << "'" << micro.name << "' " << what << " " << v << " is out of range";
            lineFail(msg.str());
        }
        return v;
    }

    uint32_t encode(const Segment &seg) {
        uint32_t word = 0;
        for (const auto &micro : seg.micros) {
            word |= micro.m->value;
            switch (micro.m->param) {
                case Param::None:
                case Param::Address:
                case Param::OptionalAddress:
                    break;
                case Param::Flag:
                    word |= ranged(micro, 1, 7, "program flag");
                    break;
                case Param::Switch:
                    word |= ranged(micro, 1, 7, "sense switch") << 3;
                    break;
                case Param::Count: {
                    uint32_t n = ranged(micro, 1, 9, "shift count");
                    if (n <= 9) word |= (1u << n) - 1;
                    break;
                }
                case Param::Raw:
                    if (micro.param) word |= ranged(micro, 0, kAddressMask, "address field");
                    break;
                case Param::Control:
                    if (micro.param) {
                        uint32_t c = ranged(micro, 0, 07700, "control field");
                        if (stage_ == 2 && (c & 077) != 0) {
                            lineFail("'" + micro.name + "' control field must be a multiple of 0100 (bits 6-11)");
                        }
                        word |= c;
                    }
                    break;
            }
        }
        if (seg.indirect) word |= kIndirectBit;
        if (!seg.syllables.empty()) {
            uint32_t addr = evalExpr(seg.syllables);
            if (stage_ == 2 && addr > kAddressMask) {
                std::ostringstream msg;
                msg << "address 0" << std::oct << addr << " is outside the 12-bit address field (0-07777)";
                if (seg.micros[0].name == "law") msg << "; use 'law i N' for -N";
                lineFail(msg.str());
            }
            word |= addr;
        }
        return word;
    }

    uint32_t resolveSyllable(const Syllable &syl) {
        if (syl.kind == SylKind::Number) return parseNumber(syl.text);
        auto it = symbols_.find(syl.text);
        if (it != symbols_.end()) return it->second;
        if (stage_ == 2) lineFail("undefined symbol '" + syl.text + "'");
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

    // An instruction word's address field is 12 bits, and the top kPdp1StackReserve words are
    // left for the runtime call stack, which starts at 4095 and grows downward.
    void checkAddressSafe(uint32_t addr) {
        if (addr >= kPdp1AddressFieldLimit) {
            std::ostringstream msg;
            msg << "address " << addr << " (0" << std::oct << addr
                << " octal) is past the pdp1's 4096-word (010000 octal) direct-addressing field limit - "
                   "program too large";
            lineFail(msg.str());
        }
        if (addr >= kPdp1StackSafeLimit) {
            std::ostringstream msg;
            msg << "address " << addr << " (0" << std::oct << addr << " octal) is within " << std::dec
                << kPdp1StackReserve
                << " words of the pdp1's 4096-word address space top, too close to where the runtime "
                   "call stack (starting at 4095, growing downward with no bounds check) will reach - "
                   "program too large";
            lineFail(msg.str());
        }
    }

    void storeWord(const std::string &sourceText, bool &lineConsumed, uint32_t word) {
        uint32_t location = symbols_["."];
        checkAddressSafe(location);
        size_t idx = static_cast<size_t>(location);
        if (mem_.size() <= idx) {
            mem_.resize(idx + 1);
            mline_.resize(idx + 1);
        }
        mem_[idx] = word;
        mline_[idx] = lineConsumed ? "" : sourceText;
        lineConsumed = true;
    }

    std::unordered_map<std::string, uint32_t> symbols_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::vector<std::optional<uint32_t>> mem_;
    std::vector<std::string> mline_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    int stage_ = 1;
};

std::string writeList(const Assembler &a) {
    std::ostringstream out;
    char buf[64];
    const auto &mem = a.mem();
    const auto &mline = a.mline();
    for (size_t i = 0; i < mem.size(); ++i) {
        if (!mem[i]) continue;
        std::snprintf(buf, sizeof(buf), "%06o: %06o\t", static_cast<unsigned>(i), *mem[i]);
        out << buf << mline[i] << "\n";
    }
    out << "\nLabels:\n";
    std::vector<std::string> names;
    for (const auto &kv : a.labels()) names.push_back(kv.first);
    std::sort(names.begin(), names.end());
    for (const auto &name : names) {
        std::snprintf(buf, sizeof(buf), " %#06o", a.labels().at(name));
        out << name << std::string(name.size() < 8 ? 8 - name.size() : 0, ' ') << buf << "\n";
    }
    return out.str();
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the exact (label, isFunc) list
// Pdp1Codegen.cpp collects.
std::string writeDebugMap(const Assembler &a, const std::string &sourcePath,
                           const std::vector<std::pair<std::string, bool>> &symbols) {
    std::ostringstream out;
    out << "FILE 1 " << sourcePath << "\n";
    std::vector<std::pair<std::string, bool>> sorted = symbols;
    std::sort(sorted.begin(), sorted.end());
    for (const auto &[name, isFunc] : sorted) {
        uint32_t addr = a.labels().at(name);
        std::string bare = name.substr(isFunc ? 3 : 2);  // strip "FN_"/"G_"
        out << "SYM " << addr << " " << bare << " " << (isFunc ? "FUNC" : "DATA") << "\n";
    }
    for (const auto &[addr, line] : a.debugLines()) {
        out << "LINE " << addr << " 1 " << line << "\n";
    }
    return out.str();
}

// A PDP-1 RIM tape is read by the read-in hardware as alternating instruction/data words: a
// `dac`/`dio` word gives the address the next (data) word is stored at, and a `jmp` word ends the
// load and starts execution at its address. So this writes one `(dac addr, data)` pair per defined
// memory word, then `jmp start`, packed 6 bits per tape line with channel 8 punched.
constexpr uint32_t kDacOpcode = 0240000;
constexpr uint32_t kJmpOpcode = 0600000;

std::string writeRim(const Assembler &a) {
    std::vector<uint32_t> words;
    const auto &mem = a.mem();
    for (size_t loc = 0; loc < mem.size(); ++loc) {
        if (!mem[loc]) continue;
        words.push_back(kDacOpcode | static_cast<uint32_t>(loc));
        words.push_back(*mem[loc]);
    }
    words.push_back(kJmpOpcode | a.base());
    return packPdp7Tape(words, /*base=*/0, /*rimSignature=*/false);
}

}  // namespace

std::string assemblePdp1(const std::string &asmText, Pdp1OutputFormat format) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler;
    assembler.run(lines);

    switch (format) {
        case Pdp1OutputFormat::List:
            return writeList(assembler);
        case Pdp1OutputFormat::Rim:
            return writeRim(assembler);
    }
    fail("unknown output format");
}

std::string assemblePdp1DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler;
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

}  // namespace rcc
