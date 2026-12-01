#include "Pdp10Assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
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

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error("Pdp10Assembler: " + msg); }

// An error tied to one assembly line; parseProgram()/Assembler::run() add the line's text and,
// inside an asm { } block, its C source line.
struct LineError {
    std::string msg;
};
[[noreturn]] void lineFail(const std::string &msg) { throw LineError{msg}; }

constexpr uint64_t kMask18 = 0777777;
constexpr uint64_t kMask36 = 0777777777777ULL;
constexpr int64_t kMax36 = 0777777777777LL;

std::string toLower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string octal(uint64_t v) {
    std::ostringstream o;
    o << "0" << std::oct << v;
    return o.str();
}

// --- Instruction table (Processor Reference Manual, Appendix A) ----------------
struct OpInfo {
    enum Kind {
        Basic,  // opcode ac,E
        Fixed,  // the AC/device field is part of the mnemonic: `code` is the 5-digit octal code
        Io,     // device,E: `code` is the 3-bit IO function
        Ibp,    // opcode 133 with AC 0
        Adjbp,  // opcode 133 with a nonzero AC
        Jrst,   // opcode 254: the AC field selects a JRST function
    } kind;
    uint32_t code;
};

const std::unordered_map<std::string, OpInfo> &opTable() {
    static const std::unordered_map<std::string, OpInfo> table = [] {
        std::unordered_map<std::string, OpInfo> t;
        auto basic = [&t](const std::string &name, uint32_t op) { t[name] = {OpInfo::Basic, op}; };
        auto family = [&basic](const std::string &name, uint32_t op, const std::vector<std::string> &suffixes) {
            for (size_t i = 0; i < suffixes.size(); i++) basic(name + suffixes[i], op + static_cast<uint32_t>(i));
        };
        auto fixed = [&t](const std::string &name, uint32_t code5) { t[name] = {OpInfo::Fixed, code5}; };

        // MUUOs MACRO names for TOPS-10/TOPS-20 monitor calls.
        for (const auto &[n, op] : std::vector<std::pair<std::string, uint32_t>>{
                 {"call", 040}, {"init", 041}, {"calli", 047}, {"open", 050}, {"ttcall", 051},
                 {"rename", 055}, {"in", 056}, {"out", 057}, {"setsts", 060}, {"stato", 061},
                 {"status", 062}, {"getsts", 062}, {"statz", 063}, {"inbuf", 064}, {"outbuf", 065},
                 {"input", 066}, {"output", 067}, {"close", 070}, {"releas", 071}, {"mtape", 072},
                 {"ugetf", 073}, {"useti", 074}, {"useto", 075}, {"lookup", 076}, {"enter", 077},
                 {"ujen", 0100}, {"jsys", 0104}}) {
            basic(n, op);
        }
        for (const auto &[n, op] : std::vector<std::pair<std::string, uint32_t>>{
                 {"gfad", 0102}, {"gfsb", 0103}, {"adjsp", 0105}, {"gfmp", 0106}, {"gfdv", 0107},
                 {"dfad", 0110}, {"dfsb", 0111}, {"dfmp", 0112}, {"dfdv", 0113},
                 {"dadd", 0114}, {"dsub", 0115}, {"dmul", 0116}, {"ddiv", 0117},
                 {"dmove", 0120}, {"dmovn", 0121}, {"fix", 0122}, {"extend", 0123},
                 {"dmovem", 0124}, {"dmovnm", 0125}, {"fixr", 0126}, {"fltr", 0127},
                 {"ufa", 0130}, {"dfn", 0131}, {"fsc", 0132},
                 {"ildb", 0134}, {"ldb", 0135}, {"idpb", 0136}, {"dpb", 0137}}) {
            basic(n, op);
        }
        t["ibp"] = {OpInfo::Ibp, 0133};
        t["adjbp"] = {OpInfo::Adjbp, 0133};

        const std::vector<std::string> fp = {"", "l", "m", "b", "r", "ri", "rm", "rb"};
        family("fad", 0140, fp);
        family("fsb", 0150, fp);
        family("fmp", 0160, fp);
        family("fdv", 0170, fp);

        const std::vector<std::string> imsMode = {"", "i", "m", "s"};
        const std::vector<std::string> imbMode = {"", "i", "m", "b"};
        family("move", 0200, imsMode);
        family("movs", 0204, imsMode);
        family("movn", 0210, imsMode);
        family("movm", 0214, imsMode);
        family("imul", 0220, imbMode);
        family("mul", 0224, imbMode);
        family("idiv", 0230, imbMode);
        family("div", 0234, imbMode);

        for (const auto &[n, op] : std::vector<std::pair<std::string, uint32_t>>{
                 {"ash", 0240}, {"rot", 0241}, {"lsh", 0242}, {"jffo", 0243}, {"ashc", 0244},
                 {"rotc", 0245}, {"lshc", 0246}, {"exch", 0250}, {"blt", 0251}, {"aobjp", 0252},
                 {"aobjn", 0253}, {"jfcl", 0255}, {"xct", 0256}, {"map", 0257},
                 {"pushj", 0260}, {"push", 0261}, {"pop", 0262}, {"popj", 0263},
                 {"jsr", 0264}, {"jsp", 0265}, {"jsa", 0266}, {"jra", 0267}}) {
            basic(n, op);
        }
        t["jrst"] = {OpInfo::Jrst, 0254};
        family("add", 0270, imbMode);
        family("sub", 0274, imbMode);

        const std::vector<std::string> cond = {"", "l", "e", "le", "a", "ge", "n", "g"};
        family("cai", 0300, cond);
        family("cam", 0310, cond);
        family("jump", 0320, cond);
        family("skip", 0330, cond);
        family("aoj", 0340, cond);
        family("aos", 0350, cond);
        family("soj", 0360, cond);
        family("sos", 0370, cond);

        const std::vector<std::string> boolNames = {"setz", "and", "andca", "setm", "andcm", "seta",
                                                    "xor", "ior", "andcb", "eqv", "setca", "orca",
                                                    "setcm", "orcm", "orcb", "seto"};
        for (size_t i = 0; i < boolNames.size(); i++) family(boolNames[i], 0400 + 4 * static_cast<uint32_t>(i), imbMode);
        family("or", 0434, imbMode);
        basic("xmovei", 0415);

        const std::vector<std::string> halfNames = {"hll", "hrl", "hllz", "hrlz", "hllo", "hrlo",
                                                    "hlle", "hrle", "hrr", "hlr", "hrrz", "hlrz",
                                                    "hrro", "hlro", "hrre", "hlre"};
        for (size_t i = 0; i < halfNames.size(); i++) family(halfNames[i], 0500 + 4 * static_cast<uint32_t>(i), imsMode);
        basic("xhlli", 0501);

        // Test instructions: T + R/L/D/S (mask source) + N/Z/C/O (modification) + skip condition.
        const char *modify = "nzco";
        const std::vector<std::pair<std::string, uint32_t>> source = {{"r", 0}, {"l", 1}, {"d", 010}, {"s", 011}};
        const std::vector<std::string> skip = {"", "e", "a", "n"};
        for (uint32_t m = 0; m < 4; m++) {
            for (const auto &[src, srcBits] : source) {
                for (uint32_t s = 0; s < 4; s++) {
                    basic("t" + src + modify[m] + skip[s], 0600 + 020 * m + srcBits + 2 * s);
                }
            }
        }

        for (const auto &[n, f] : std::vector<std::pair<std::string, uint32_t>>{
                 {"blki", 0}, {"datai", 1}, {"blko", 2}, {"datao", 3},
                 {"cono", 4}, {"coni", 5}, {"consz", 6}, {"conso", 7}}) {
            t[n] = {OpInfo::Io, f};
        }

        for (const auto &[n, c] : std::vector<std::pair<std::string, uint32_t>>{
                 {"portal", 025404}, {"jrstf", 025410}, {"halt", 025420}, {"xjrstf", 025424},
                 {"xjen", 025430}, {"xpcw", 025434}, {"jen", 025450}, {"sfm", 025460},
                 {"jfov", 025504}, {"jcry1", 025510}, {"jcry0", 025520}, {"jcry", 025530}, {"jov", 025540},
                 {"aprid", 070000}, {"wrfil", 070010}, {"rdera", 070040}, {"sbdiag", 070050},
                 {"clrpt", 070110}, {"swpia", 070144}, {"swpva", 070150}, {"swpua", 070154},
                 {"swpio", 070164}, {"swpvo", 070170}, {"swpuo", 070174}, {"rdperf", 070200},
                 {"rdtime", 070204}, {"wrpae", 070210}, {"rdmact", 070240}, {"rdeact", 070244}}) {
            fixed(n, c);
        }

        // Extended-instruction words (the word at EXTEND's E): the opcode in bits 0-8, AC 0.
        for (const auto &[n, op] : std::vector<std::pair<std::string, uint32_t>>{
                 {"cmpsl", 001}, {"cmpse", 002}, {"cmpsle", 003}, {"edit", 004}, {"cmpsge", 005},
                 {"cmpsn", 006}, {"cmpsg", 007}, {"cvtdbo", 010}, {"cvtdbt", 011}, {"cvtbdo", 012},
                 {"cvtbdt", 013}, {"movso", 014}, {"movst", 015}, {"movslj", 016}, {"movsrj", 017},
                 {"xblt", 020}, {"gsngl", 021}, {"gdble", 022}, {"gdfix", 023}, {"gfix", 024},
                 {"gdfixr", 025}, {"gfixr", 026}, {"dgfltr", 027}, {"gfltr", 030}, {"gfsc", 031}}) {
            fixed(n, op << 6);
        }
        return t;
    }();
    return table;
}

// Mnemonics of other PDP-10 processors, rejected with the processor's name.
const std::unordered_map<std::string, std::string> &otherModelTable() {
    static const std::unordered_map<std::string, std::string> table = [] {
        std::unordered_map<std::string, std::string> t;
        for (const char *n : {"umove", "umovem", "tioe", "tion", "rdio", "wrio", "bsio", "bcio", "tioeb",
                              "tionb", "rdiob", "wriob", "bsiob", "bciob", "wrapr", "rdapr", "wrpi", "rdpi",
                              "rdubr", "wrubr", "wrebr", "rdebr", "rdspb", "rdcsb", "rdpur", "rdcstm", "rdtim",
                              "rdint", "rdhsb", "wrspb", "wrcsb", "wrpur", "wrcstm", "wrtim", "wrint", "wrhsb"}) {
            t[n] = "the KS10";
        }
        t["rsw"] = "the KA10 and KI10";
        return t;
    }();
    return table;
}

// JRST functions the KL10 defines (manual table 2-72); 3, 11, 13, 15, 16 and 17 execute as MUUOs.
bool klJrstFunction(uint32_t f) {
    switch (f) {
        case 0: case 1: case 2: case 4: case 5: case 6: case 7: case 010: case 012: case 014:
            return true;
        default:
            return false;
    }
}

const std::unordered_map<std::string, uint32_t> &internalDevices() {
    static const std::unordered_map<std::string, uint32_t> table = {
        {"apr", 0}, {"pi", 04}, {"pag", 010}, {"cca", 014}, {"tim", 020}, {"mtr", 024}};
    return table;
}

// --- Parsing ----------------------------------------------------------------
enum class SylKind { Number, Symbol, Group };
struct Syllable {
    char sign = 0;
    SylKind kind = SylKind::Number;
    std::string text;
    std::vector<Syllable> group;
};

struct Operand {
    bool bracket = false;
    std::string prefix;  // the word before '[' (only `i` is meaningful)
    std::vector<Syllable> expr;
};

struct Line {
    std::string sourceText;
    int srcLine = 0;  // C source line for asm { } text, 0 for generated code
    std::vector<std::string> labels;
    enum Kind { None, Equate, Org, Dw, Xwd, Instr, DebugLine } kind = None;
    int debugLine = 0;
    std::string equateName;
    std::string mnemonic;
    std::vector<Operand> operands;
};

std::vector<Syllable> exprToSyllables(RccAsmParser::ExprContext *ctx) {
    std::vector<Syllable> result;
    for (auto *syl : ctx->syllable()) {
        Syllable s;
        if (auto *sg = syl->sign()) s.sign = sg->PLUS() ? '+' : '-';
        auto *atom = syl->atom();
        if (atom->expr() != nullptr) {
            s.kind = SylKind::Group;
            s.group = exprToSyllables(atom->expr());
        } else if (atom->NUMBER()) {
            s.kind = SylKind::Number;
            s.text = atom->NUMBER()->getText();
        } else {
            s.kind = SylKind::Symbol;
            s.text = atom->IDENT()->getText();
        }
        result.push_back(std::move(s));
    }
    return result;
}

std::string withSourceLine(int srcLine, const std::string &text, const std::string &msg) {
    std::string where = text.empty() ? "" : " in '" + text + "'";
    if (srcLine <= 0) return msg + where;
    return "line " + std::to_string(srcLine) + ": asm { ... }: " + msg + where;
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

void buildLine(RccAsmParser::LineContext *ctx, Line &line) {
    for (auto *lbl : ctx->label()) line.labels.push_back(lbl->IDENT()->getText());
    auto *stmt = ctx->statement();
    if (stmt == nullptr) return;
    if (auto *assign = dynamic_cast<RccAsmParser::AssignStmtContext *>(stmt)) {
        line.kind = Line::Equate;
        line.equateName = assign->lhs->getText();
        line.operands.push_back({false, "", exprToSyllables(assign->rhs)});
        return;
    }
    if (dynamic_cast<RccAsmParser::TimesStmtContext *>(stmt)) lineFail("'times' isn't part of the pdp10 dialect");
    auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(stmt);
    if (!instr) lineFail("unrecognized statement");
    if (instr->mnemonic->getType() == RccAsmParser::NUMBER) {
        lineFail("a number isn't an instruction; use 'dw' for a data word");
    }
    for (auto *op : instr->operand()) {
        Operand o;
        o.bracket = op->LBRACKET() != nullptr;
        if (op->size) o.prefix = toLower(op->size->getText());
        o.expr = exprToSyllables(op->expr());
        line.operands.push_back(std::move(o));
    }
    std::string mnemonic = toLower(instr->mnemonic->getText());
    if (mnemonic == "org") {
        line.kind = Line::Org;
        if (line.operands.size() != 1 || line.operands[0].bracket) lineFail("'org' takes one address");
        return;
    }
    if (mnemonic == "dw") {
        line.kind = Line::Dw;
        if (line.operands.empty()) lineFail("'dw' needs at least one value");
        for (const auto &o : line.operands) {
            if (o.bracket) lineFail("a 'dw' value can't be bracketed");
        }
        return;
    }
    if (mnemonic == "xwd") {
        line.kind = Line::Xwd;
        if (line.operands.size() != 2) lineFail("'xwd' takes two halves (left,right)");
        for (const auto &o : line.operands) {
            if (o.bracket) lineFail("an 'xwd' half can't be bracketed");
        }
        return;
    }
    if (mnemonic == "__line") {
        if (line.operands.size() != 1 || line.operands[0].bracket || line.operands[0].expr.size() != 1 ||
            line.operands[0].expr[0].kind != SylKind::Number || line.operands[0].expr[0].sign != 0) {
            lineFail("__line takes exactly one bare non-negative number");
        }
        line.kind = Line::DebugLine;
        line.debugLine = std::atoi(line.operands[0].expr[0].text.c_str());
        return;
    }
    line.kind = Line::Instr;
    line.mnemonic = mnemonic;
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
        if (auto *instr = dynamic_cast<RccAsmParser::InstrStmtContext *>(lineCtx->statement())) {
            if (instr->mnemonic->getText() == "__asmline") continue;
        }
        Line line;
        antlr4::Token *start = lineCtx->getStart();
        antlr4::Token *stop = lineCtx->NEWLINE()->getSymbol();
        line.sourceText = text.substr(start->getStartIndex(), stop->getStartIndex() - start->getStartIndex());
        size_t cut = line.sourceText.find(';');
        if (cut != std::string::npos) line.sourceText.erase(cut);
        while (!line.sourceText.empty() && std::isspace(static_cast<unsigned char>(line.sourceText.back()))) {
            line.sourceText.pop_back();
        }
        size_t b = line.sourceText.find_first_not_of(" \t");
        line.sourceText = b == std::string::npos ? "" : line.sourceText.substr(b);
        size_t phys = start->getLine();
        line.srcLine = phys < srcLines.size() ? srcLines[phys] : 0;
        try {
            buildLine(lineCtx, line);
        } catch (const LineError &e) {
            fail(withSourceLine(line.srcLine, line.sourceText, e.msg));
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

// One pending fixup, turned into an ObjRelocation once assembly is done.
struct Relocation {
    uint32_t wordOffset;
    std::string symbolName;
    uint16_t kind;
};

// An evaluated expression: its value plus what a linker would still have to add. `localWeight`
// counts this object's own labels (+1 added, -1 subtracted); `external` names an undefined
// symbol, valid only in object mode.
struct Value {
    int64_t v = 0;
    int localWeight = 0;
    std::string external;
    int externalSign = 0;
};

// --- Two-pass assembly ----------------------------------------------------
class Assembler {
   public:
    explicit Assembler(bool allowExternal) : allowExternal_(allowExternal) {}

    void run(const std::vector<Line> &lines) {
        for (stage_ = 1; stage_ <= 2; stage_++) {
            words_.clear();
            relocations_.clear();
            debugLines_.clear();
            offset_ = 0;
            orgBase_ = 0;
            for (const auto &line : lines) {
                try {
                    processLine(line);
                } catch (const LineError &e) {
                    fail(withSourceLine(line.srcLine, line.sourceText, e.msg));
                }
            }
        }
    }

    // Word-unit text: one entry per 36-bit word; `org`, labels and offsets are word addresses.
    const std::vector<uint64_t> &words() const { return words_; }
    uint32_t orgBase() const { return orgBase_; }
    const std::unordered_map<std::string, uint32_t> &labels() const { return labels_; }
    const std::vector<Relocation> &relocations() const { return relocations_; }
    // (address, source line) pairs from every "__line N", in address order.
    const std::vector<std::pair<uint32_t, int>> &debugLines() const { return debugLines_; }

   private:
    void processLine(const Line &line) {
        for (const auto &lbl : line.labels) {
            if (stage_ == 1 && (labels_.count(lbl) || equates_.count(lbl))) lineFail("label '" + lbl + "' is defined twice");
            labels_[lbl] = orgBase_ + offset_;
        }
        switch (line.kind) {
            case Line::None:
                return;
            case Line::Equate: {
                if (stage_ == 1 && labels_.count(line.equateName)) lineFail("'" + line.equateName + "' is already a label");
                Value v = eval(line.operands[0].expr);
                if (!v.external.empty()) lineFail("'" + line.equateName + "' can't be defined from an undefined symbol");
                equates_[line.equateName] = v;
                return;
            }
            case Line::Org: {
                Value v = eval(line.operands[0].expr);
                if (v.v < 0 || v.v > static_cast<int64_t>(kMask18)) lineFail("'org' address out of range (0-0777777)");
                if (!words_.empty()) lineFail("'org' must come before the first word");
                orgBase_ = static_cast<uint32_t>(v.v);
                offset_ = 0;
                return;
            }
            case Line::Dw:
                for (const auto &o : line.operands) {
                    Value v = eval(o.expr);
                    checkRange(v.v, -(kMax36 / 2 + 1), kMax36, "data word");
                    relocate(v);
                    emit36(static_cast<uint64_t>(v.v) & kMask36);
                }
                return;
            case Line::Xwd: {
                Value left = eval(line.operands[0].expr);
                Value right = eval(line.operands[1].expr);
                checkRange(left.v, -0400000, 0777777, "left half");
                checkRange(right.v, -0400000, 0777777, "right half");
                if (allowExternal_ && (left.localWeight != 0 || !left.external.empty())) {
                    lineFail("an address in the left half can't be relocated in an object file");
                }
                relocate(right);
                emit36(((static_cast<uint64_t>(left.v) & kMask18) << 18) | (static_cast<uint64_t>(right.v) & kMask18));
                return;
            }
            case Line::Instr:
                encodeInstr(line);
                return;
            case Line::DebugLine:
                if (stage_ == 2) debugLines_.push_back({orgBase_ + offset_, line.debugLine});
                return;
        }
    }

    static int64_t parseNumber(const std::string &t) {
        int base = 10;
        std::string digits = t;
        if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
            base = 16;
            digits = t.substr(2);
        } else if (t.size() > 1 && t[0] == '0') {
            base = 8;
            digits = t.substr(1);
            if (digits.find_first_of("89") != std::string::npos) lineFail("'" + t + "' isn't a valid octal number");
        }
        uint64_t v = 0;
        for (char c : digits) {
            int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : std::tolower(static_cast<unsigned char>(c)) - 'a' + 10;
            v = v * static_cast<uint64_t>(base) + static_cast<uint64_t>(d);
            if (v > static_cast<uint64_t>(kMax36)) lineFail("number '" + t + "' doesn't fit in 36 bits");
        }
        return static_cast<int64_t>(v);
    }

    Value evalSyllable(const Syllable &syl) {
        Value r;
        if (syl.kind == SylKind::Group) return eval(syl.group);
        if (syl.kind == SylKind::Number) {
            r.v = parseNumber(syl.text);
            return r;
        }
        if (auto it = equates_.find(syl.text); it != equates_.end()) return it->second;
        if (auto it = labels_.find(syl.text); it != labels_.end()) {
            r.v = it->second;
            r.localWeight = 1;
            return r;
        }
        std::string lower = toLower(syl.text);
        if (opTable().count(lower) || otherModelTable().count(lower)) {
            lineFail("instruction name '" + syl.text + "' used as an operand");
        }
        if (stage_ == 2) {
            if (!allowExternal_) lineFail("undefined symbol '" + syl.text + "'");
            r.external = syl.text;
            r.externalSign = 1;
        }
        return r;
    }

    // Sums signed syllables. Every syllable after the first needs an explicit '+' or '-'.
    Value eval(const std::vector<Syllable> &syls) {
        if (syls.empty()) lineFail("missing expression");
        Value total;
        for (size_t i = 0; i < syls.size(); i++) {
            const Syllable &syl = syls[i];
            if (i > 0 && syl.sign == 0) {
                lineFail("unexpected '" + (syl.kind == SylKind::Group ? std::string("(...)") : syl.text) +
                         "' (join terms with + or -)");
            }
            Value v = evalSyllable(syl);
            int s = syl.sign == '-' ? -1 : 1;
            total.v += s * v.v;
            if (total.v > kMax36 || total.v < -kMax36) lineFail("expression doesn't fit in 36 bits");
            total.localWeight += s * v.localWeight;
            if (!v.external.empty()) {
                if (!total.external.empty()) lineFail("an expression can name only one undefined symbol");
                total.external = v.external;
                total.externalSign = s * v.externalSign;
            }
        }
        return total;
    }

    int64_t evalConst(const std::vector<Syllable> &syls, const std::string &what) {
        Value v = eval(syls);
        if (v.localWeight != 0 || !v.external.empty()) {
            if (stage_ == 2 || !v.external.empty()) lineFail(what + " must be a constant, not an address");
        }
        return v.v;
    }

    void checkRange(int64_t v, int64_t lo, int64_t hi, const std::string &what) {
        if (stage_ == 2 && (v < lo || v > hi)) {
            lineFail(what + " " + (v < 0 ? "-" + octal(static_cast<uint64_t>(-v)) : octal(static_cast<uint64_t>(v))) +
                     " out of range (" + (lo < 0 ? "-" + octal(static_cast<uint64_t>(-lo)) : octal(static_cast<uint64_t>(lo))) +
                     " to " + octal(static_cast<uint64_t>(hi)) + ")");
        }
    }

    // Records the relocations `v` still needs at the current word, in object mode.
    void relocate(const Value &v) {
        if (!allowExternal_) return;
        if (v.localWeight < 0 || v.localWeight > 1 || v.externalSign < 0 ||
            (v.localWeight == 1 && !v.external.empty())) {
            lineFail("expression isn't a relocatable address (label + constant)");
        }
        if (stage_ != 2) return;
        if (v.localWeight == 1) relocations_.push_back({offset_, "..", kPdp10RelocAbs18});
        if (!v.external.empty()) relocations_.push_back({offset_, v.external, kPdp10RelocAbs18});
    }

    void emit36(uint64_t w) {
        words_.push_back(w & kMask36);
        offset_ += 1;
    }

    // The I, X and Y fields (bits 13-35) of an effective-address operand.
    uint64_t encodeE(const Operand &o) {
        bool indirect = false;
        int index = 0;
        Value y;
        if (o.bracket) {
            if (!o.prefix.empty()) {
                if (o.prefix != "i") lineFail("unknown operand prefix '" + o.prefix + "' (only 'i' marks indirection)");
                indirect = true;
            }
            const auto &syls = o.expr;
            if (syls[0].sign != 0 || syls[0].kind == SylKind::Group) {
                lineFail("'[...]' must start with an index register, e.g. '[3+4]'");
            }
            index = static_cast<int>(evalConst({syls[0]}, "index register"));
            std::vector<Syllable> disp(syls.begin() + 1, syls.end());
            if (!disp.empty()) {
                if (disp[0].sign == 0) lineFail("'[...]' index register and displacement are joined with + or -");
                y = eval(disp);
            }
        } else {
            if (!o.prefix.empty()) lineFail("unexpected '" + o.prefix + "'");
            std::vector<Syllable> syls = o.expr;
            if (syls.size() > 1 && syls[0].sign == 0 && syls[0].kind == SylKind::Symbol && toLower(syls[0].text) == "i") {
                indirect = true;
                syls.erase(syls.begin());
                if (syls[0].sign != 0) lineFail("'i' must be followed by an address, not '+'/'-'");
            }
            if (syls.size() > 0 && syls.back().kind == SylKind::Group && syls.back().sign == 0) {
                index = static_cast<int>(evalConst(syls.back().group, "index register"));
                syls.pop_back();
            }
            if (!syls.empty()) y = eval(syls);
        }
        if (index < 0 || index > 15) lineFail("index register " + std::to_string(index) + " out of range (0-15)");
        checkRange(y.v, -0400000, 0777777, "address");
        relocate(y);
        return (static_cast<uint64_t>(indirect) << 22) | (static_cast<uint64_t>(index) << 18) |
               (static_cast<uint64_t>(y.v) & kMask18);
    }

    uint32_t evalAc(const Operand &o, const std::string &mnemonic) {
        if (o.bracket || !o.prefix.empty()) lineFail("'" + mnemonic + "': the accumulator can't be bracketed");
        int64_t v = evalConst(o.expr, "accumulator");
        if (v < 0 || v > 15) lineFail("'" + mnemonic + "': accumulator " + std::to_string(v) + " out of range (0-15)");
        return static_cast<uint32_t>(v);
    }

    uint32_t evalDevice(const Operand &o, const std::string &mnemonic) {
        if (o.bracket || !o.prefix.empty()) lineFail("'" + mnemonic + "': the device code can't be bracketed");
        if (o.expr.size() == 1 && o.expr[0].sign == 0 && o.expr[0].kind == SylKind::Symbol) {
            auto it = internalDevices().find(toLower(o.expr[0].text));
            if (it != internalDevices().end() && !equates_.count(o.expr[0].text) && !labels_.count(o.expr[0].text)) {
                return it->second;
            }
        }
        int64_t v = evalConst(o.expr, "device code");
        if (v < 0 || v > 0774 || v % 4 != 0) {
            lineFail("'" + mnemonic + "': device code " + octal(static_cast<uint64_t>(v < 0 ? -v : v)) +
                     " isn't a multiple of 4 from 0 to 0774");
        }
        return static_cast<uint32_t>(v);
    }

    void encodeInstr(const Line &line) {
        const std::string &m = line.mnemonic;
        auto it = opTable().find(m);
        if (it == opTable().end()) {
            auto other = otherModelTable().find(m);
            if (other != otherModelTable().end()) {
                lineFail("'" + m + "' is an instruction of " + other->second + ", not the KL10 the pdp10 target assembles for");
            }
            lineFail("unknown instruction '" + m + "'");
        }
        const OpInfo &op = it->second;
        const auto &ops = line.operands;
        static const Operand kZero{false, "", {Syllable{0, SylKind::Number, "0", {}}}};

        if (op.kind == OpInfo::Fixed) {
            if (ops.size() > 1) lineFail("'" + m + "' takes at most one operand (E); its AC field is fixed");
            emit36((static_cast<uint64_t>(op.code) << 21) | encodeE(ops.empty() ? kZero : ops[0]));
            return;
        }
        if (ops.empty()) lineFail("'" + m + "' needs an operand");
        if (ops.size() > 2) lineFail("'" + m + "' takes at most two operands");
        const Operand &eOp = ops.back();

        if (op.kind == OpInfo::Io) {
            if (ops.size() != 2) lineFail("'" + m + "' needs a device and an address (device,E)");
            uint32_t dev = evalDevice(ops[0], m);
            uint64_t word = (static_cast<uint64_t>(7) << 33) | (static_cast<uint64_t>(dev >> 2) << 26) |
                            (static_cast<uint64_t>(op.code) << 23);
            emit36(word | encodeE(eOp));
            return;
        }

        uint32_t ac = ops.size() == 2 ? evalAc(ops[0], m) : 0;
        if (op.kind == OpInfo::Ibp && ac != 0) lineFail("'ibp' takes no accumulator (a nonzero AC is 'adjbp')");
        if (op.kind == OpInfo::Adjbp && ac == 0) lineFail("'adjbp' needs a nonzero accumulator (AC 0 is 'ibp')");
        if (op.kind == OpInfo::Jrst && !klJrstFunction(ac)) {
            lineFail("'jrst' function " + octal(ac) + " doesn't exist on the KL10 (it executes as an MUUO)");
        }
        uint64_t word = (static_cast<uint64_t>(op.code) << 27) | (static_cast<uint64_t>(ac) << 23);
        emit36(word | encodeE(eOp));
    }

    std::vector<uint64_t> words_;
    std::unordered_map<std::string, uint32_t> labels_;
    std::unordered_map<std::string, Value> equates_;
    std::vector<Relocation> relocations_;
    std::vector<std::pair<uint32_t, int>> debugLines_;
    uint32_t offset_ = 0;
    uint32_t orgBase_ = 0;
    int stage_ = 1;
    bool allowExternal_;
};

// Packs words into the 5-byte-per-word image Pdp10LinkerFactory.cpp's read36()/write36() use:
// the top 4 bits in the first byte's low nibble, then 32 bits big-endian.
std::vector<uint8_t> packWords(const std::vector<uint64_t> &words) {
    std::vector<uint8_t> bytes;
    bytes.reserve(words.size() * 5);
    for (uint64_t w : words) {
        w &= kMask36;
        bytes.push_back(static_cast<uint8_t>((w >> 32) & 0xF));
        bytes.push_back(static_cast<uint8_t>((w >> 24) & 0xFF));
        bytes.push_back(static_cast<uint8_t>((w >> 16) & 0xFF));
        bytes.push_back(static_cast<uint8_t>((w >> 8) & 0xFF));
        bytes.push_back(static_cast<uint8_t>(w & 0xFF));
    }
    return bytes;
}

// Word addresses and offsets become byte offsets (5 bytes per word) in the ObjectFile.
ObjectFile buildObjectFile(const Assembler &a) {
    ObjectFile obj;
    obj.machineType = kPdp10CoffMachine;
    obj.textBytes = packWords(a.words());

    for (const auto &kv : a.labels()) {
        obj.symbols.push_back({kv.first, (kv.second - a.orgBase()) * 5, /*isDefined=*/true});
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
        obj.relocations.push_back({r.wordOffset * 5, r.symbolName, r.kind});
    }
    return obj;
}

// Plain-text FILE/SYM/LINE debug map. `symbols` is the codegen's (label, isFunc) list.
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

std::string assemblePdp10(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/false);
    assembler.run(lines);
    std::vector<uint8_t> bytes = packWords(assembler.words());
    return std::string(bytes.begin(), bytes.end());
}

std::string assemblePdp10DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(allowExternal);
    assembler.run(lines);
    return writeDebugMap(assembler, sourcePath, symbols);
}

ObjectFile assemblePdp10Object(const std::string &asmText) {
    std::vector<Line> lines = parseProgram(asmText);
    Assembler assembler(/*allowExternal=*/true);
    assembler.run(lines);
    return buildObjectFile(assembler);
}

}  // namespace rcc
