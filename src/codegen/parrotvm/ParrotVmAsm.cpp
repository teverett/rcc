#include "ParrotVmAsm.h"

#include <cctype>
#include <climits>
#include <cstring>
#include <cstdint>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace rcc::parrotvm {

namespace {

const std::vector<OpInfo> kOps = {
#include "ParrotOpTable.inc"
};

// Operand as IMCC classifies it: a register or constant of set I/N/S/P, a label, or a key
// (the bracketed operand after an aggregate).
struct Operand {
    char set = 'I';
    bool isConst = false;
    bool isLabel = false;
    bool isKey = false;
    std::string text;
};

[[noreturn]] void fail(const std::string &msg) { throw std::runtime_error(msg); }

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

bool isIdent(const std::string &s) {
    if (s.empty() || !isIdentStart(s[0])) return false;
    for (char c : s) {
        if (!isIdentChar(c)) return false;
    }
    return true;
}

bool allDigits(const std::string &s, size_t from, int base) {
    if (from >= s.size()) return false;
    for (size_t i = from; i < s.size(); i++) {
        char c = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
        int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : 99;
        if (d >= base) return false;
    }
    return true;
}

// Integer constant as IMCC's lexer reads it: optionally signed decimal, or 0x/0b/0o. The value
// must fit Parrot's 64-bit INTVAL.
bool parseIntConst(const std::string &s) {
    size_t i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        neg = s[i] == '-';
        i++;
    }
    int base = 10;
    if (s.size() > i + 1 && s[i] == '0' && std::strchr("xXbBoO", s[i + 1])) {
        base = (s[i + 1] == 'x' || s[i + 1] == 'X') ? 16 : (s[i + 1] == 'b' || s[i + 1] == 'B') ? 2 : 8;
        i += 2;
    }
    if (!allDigits(s, i, base)) return false;
    unsigned long long v = 0;
    try {
        v = std::stoull(s.substr(i), nullptr, base);
    } catch (const std::out_of_range &) {
        fail("integer constant '" + s + "' does not fit Parrot's 64-bit INTVAL");
    }
    unsigned long long limit = neg ? static_cast<unsigned long long>(LLONG_MAX) + 1 : LLONG_MAX;
    if (v > limit) fail("integer constant '" + s + "' does not fit Parrot's 64-bit INTVAL");
    return true;
}

bool isFloatConst(const std::string &s) {
    size_t i = 0;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) i++;
    size_t digitsBefore = 0, digitsAfter = 0;
    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) i++, digitsBefore++;
    bool dot = false;
    if (i < s.size() && s[i] == '.') {
        dot = true;
        i++;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) i++, digitsAfter++;
    }
    if (digitsBefore + digitsAfter == 0) return false;
    bool exp = false;
    if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        exp = true;
        i++;
        if (i < s.size() && (s[i] == '+' || s[i] == '-')) i++;
        size_t expDigits = 0;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) i++, expDigits++;
        if (expDigits == 0) return false;
    }
    return i == s.size() && (dot || exp);
}

bool isStringConst(const std::string &s) {
    if (s.size() < 2) return false;
    char q = s[0];
    if ((q != '\'' && q != '"') || s.back() != q) return false;
    for (size_t i = 1; i + 1 < s.size(); i++) {
        if (q == '"' && s[i] == '\\') {
            i++;
            if (i + 1 >= s.size()) return false;
            continue;
        }
        if (s[i] == q) return false;
    }
    return true;
}

// The named PMC locals every generated sub declares (see ParrotVmCodegen.h).
bool isNamedPmcLocal(const std::string &s) { return s == "mem" || s == "regs" || s == "funcs"; }

bool isReservedLabel(const std::string &s) { return isNamedPmcLocal(s) || s.rfind("rcc", 0) == 0; }

// A register, constant, named local or label; never a key.
Operand parseScalar(const std::string &text) {
    Operand o;
    o.text = text;
    if (text.empty()) fail("missing operand");
    if (text[0] == '$') {
        if (text.size() >= 3 && std::strchr("INSP", text[1]) && allDigits(text, 2, 10)) {
            if (text.size() > 5 || std::stoi(text.substr(2)) >= kFirstCodegenRegister) {
                fail("register '" + text + "' is out of range: asm { } blocks may use $" + text.substr(1, 1) +
                     "0-$" + text.substr(1, 1) + std::to_string(kFirstCodegenRegister - 1));
            }
            o.set = text[1];
            return o;
        }
        fail("'" + text + "' is not a valid register name (expected $I<n>, $N<n>, $S<n> or $P<n>)");
    }
    if (text.size() >= 2 && text.size() <= 3 && std::strchr("INSP", text[0]) && allDigits(text, 1, 10)) {
        fail("'" + text + "' is a PASM register name; PIR registers are written $" + text);
    }
    if (isStringConst(text)) {
        o.set = 'S';
        o.isConst = true;
        return o;
    }
    if (isFloatConst(text)) {
        o.set = 'N';
        o.isConst = true;
        return o;
    }
    if (std::isdigit(static_cast<unsigned char>(text[0])) || text[0] == '-' || text[0] == '+') {
        if (!parseIntConst(text)) fail("invalid numeric constant '" + text + "'");
        o.set = 'I';
        o.isConst = true;
        return o;
    }
    if (isNamedPmcLocal(text)) {
        o.set = 'P';
        return o;
    }
    if (isIdent(text)) {
        if (isReservedLabel(text)) fail("label name '" + text + "' is reserved for rcc's generated code");
        o.isLabel = true;
        o.set = 'I';
        o.isConst = true;
        return o;
    }
    fail("invalid operand '" + text + "'");
}

Operand parseKey(const std::string &text) {
    Operand k;
    k.text = text;
    k.isKey = true;
    if (text.find(';') != std::string::npos) {
        // A multi-dimensional key is a constant key built from its parts.
        std::stringstream parts(text);
        std::string part;
        while (std::getline(parts, part, ';')) {
            Operand p = parseScalar(trim(part));
            if (p.isLabel || p.set == 'N') fail("invalid key component '" + trim(part) + "'");
        }
        k.set = 'S';
        k.isConst = true;
        return k;
    }
    Operand p = parseScalar(trim(text));
    if (p.isLabel) fail("invalid key '" + text + "'");
    if (p.set == 'N') fail("a key cannot be a float ('" + text + "')");
    k.set = p.set;
    k.isConst = p.isConst;
    return k;
}

// IMCC's suffix for one operand (compilers/imcc/parser_util.c op_fullname()).
std::string suffixOf(const Operand &o) {
    if (o.isLabel) return "ic";
    if (o.isKey) {
        if (o.set == 'S' || o.set == 'N') return "kc";
        if (o.set == 'P') return "k";
        return o.isConst ? "kic" : "ki";
    }
    std::string s(1, static_cast<char>(std::tolower(static_cast<unsigned char>(o.set))));
    if (o.isConst) s += "c";
    return s;
}

// The kind code ParrotOpTable.inc uses for an operand in this position.
char kindOf(const Operand &o) {
    if (o.isLabel) return 'L';
    if (o.isKey) {
        if (o.set == 'S' || o.set == 'N') return 'k';
        if (o.set == 'P') return 'K';
        return o.isConst ? 'j' : 'J';
    }
    return o.isConst ? static_cast<char>(std::tolower(static_cast<unsigned char>(o.set))) : o.set;
}

std::string fullNameOf(const std::string &name, const std::vector<Operand> &ops) {
    std::string full = name;
    for (const auto &o : ops) full += "_" + suffixOf(o);
    return full;
}

const std::unordered_map<std::string, const OpInfo *> &byFullName() {
    static const std::unordered_map<std::string, const OpInfo *> m = [] {
        std::unordered_map<std::string, const OpInfo *> r;
        for (const auto &op : kOps) r[op.fullName] = &op;
        return r;
    }();
    return m;
}

// A row matches only if every label operand sits in a label position and every label position
// holds a label (IMCC would also take a raw integer branch offset there).
bool kindsMatch(const OpInfo &op, const std::vector<Operand> &ops) {
    std::string kinds = op.kinds;
    if (kinds.size() != ops.size()) return false;
    for (size_t i = 0; i < ops.size(); i++) {
        char want = kinds[i];
        char got = kindOf(ops[i]);
        if (want == got) continue;
        return false;
    }
    return true;
}

const OpInfo *lookup(const std::string &name, const std::vector<Operand> &ops) {
    auto it = byFullName().find(fullNameOf(name, ops));
    if (it == byFullName().end()) return nullptr;
    return it->second;
}

std::string describe(const std::vector<Operand> &ops) {
    std::string out;
    for (size_t i = 0; i < ops.size(); i++) {
        const Operand &o = ops[i];
        std::string d = o.isLabel ? "label"
                        : o.isKey ? "key"
                        : o.set == 'I' ? (o.isConst ? "int constant" : "int register")
                        : o.set == 'N' ? (o.isConst ? "float constant" : "float register")
                        : o.set == 'S' ? (o.isConst ? "string constant" : "string register")
                                       : "PMC register";
        out += (i ? ", " : "") + d;
    }
    return out.empty() ? "no operands" : out;
}

// Splits on commas outside quotes and brackets.
std::vector<std::string> splitOperands(const std::string &text) {
    std::vector<std::string> out;
    std::string cur;
    char quote = 0;
    int depth = 0;
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (quote) {
            cur += c;
            if (c == '\\' && quote == '"' && i + 1 < text.size()) {
                cur += text[++i];
            } else if (c == quote) {
                quote = 0;
            }
            continue;
        }
        if (c == '\'' || c == '"') {
            quote = c;
        } else if (c == '[') {
            depth++;
        } else if (c == ']') {
            depth--;
            if (depth < 0) fail("unbalanced ']'");
        } else if (c == ',' && depth == 0) {
            out.push_back(trim(cur));
            cur.clear();
            continue;
        }
        cur += c;
    }
    if (quote) fail("unterminated string constant");
    if (depth != 0) fail("unbalanced '['");
    out.push_back(trim(cur));
    return out;
}

std::vector<Operand> parseOperands(const std::string &text) {
    std::vector<Operand> ops;
    if (trim(text).empty()) return ops;
    for (const std::string &piece : splitOperands(text)) {
        if (piece.empty()) fail("empty operand");
        size_t open = piece.find('[');
        if (open != std::string::npos && piece[0] != '\'' && piece[0] != '"') {
            if (piece.back() != ']') fail("invalid keyed operand '" + piece + "'");
            Operand agg = parseScalar(trim(piece.substr(0, open)));
            if (agg.set != 'P' || agg.isConst || agg.isLabel) {
                fail("only a PMC register can be indexed with a key ('" + piece + "')");
            }
            ops.push_back(agg);
            ops.push_back(parseKey(trim(piece.substr(open + 1, piece.size() - open - 2))));
            continue;
        }
        ops.push_back(parseScalar(piece));
    }
    return ops;
}

// compilers/imcc/parser_util.c try_rev_cmp(): gt/ge become lt/le with their two compared
// operands swapped.
bool reverseCompare(std::string &name, std::vector<Operand> &ops) {
    int swapAt;
    std::string newName;
    if (name == "gt" || name == "ge") {
        swapAt = 0;
        newName = name == "gt" ? "lt" : "le";
    } else if (name == "isgt" || name == "isge") {
        swapAt = 1;
        newName = name == "isgt" ? "islt" : "isle";
    } else {
        return false;
    }
    if (ops.size() <= static_cast<size_t>(swapAt + 1)) return false;
    if (ops[swapAt + 1].set == 'P' && !ops[swapAt + 1].isConst) return false;
    std::swap(ops[swapAt], ops[swapAt + 1]);
    name = newName;
    return true;
}

// compilers/imcc/parser_util.c try_find_op(): an integer operand of a float op is converted
// to a float (a constant directly, a register through an inserted `set`).
bool coerceToNum(const std::string &name, std::vector<Operand> &ops) {
    auto isPlainI = [](const Operand &o) { return o.set == 'I' && !o.isLabel && !o.isKey; };
    bool changed = false;
    if (ops.size() == 3 && ops[0].set == 'N' && !ops[0].isKey) {
        if (isPlainI(ops[1])) ops[1].set = 'N', changed = true;
        if (isPlainI(ops[2])) ops[2].set = 'N', changed = true;
    } else if (ops.size() == 3 && ops[1].set == 'N' && isPlainI(ops[0]) && ops[2].isLabel) {
        ops[0].set = 'N';
        changed = true;
    } else if (ops.size() == 2 && ops[0].set == 'N' && !ops[0].isKey && isPlainI(ops[1]) && name != "fact") {
        ops[1].set = 'N';
        changed = true;
    }
    return changed;
}

}  // namespace

const std::vector<OpInfo> &opTable() { return kOps; }

const OpInfo &resolveInstruction(const std::string &text, std::vector<std::string> &labelRefs) {
    std::string line = trim(text);
    size_t nameEnd = 0;
    while (nameEnd < line.size() && isIdentChar(line[nameEnd])) nameEnd++;
    std::string name = line.substr(0, nameEnd);
    if (name.empty() || !isIdentStart(name[0])) {
        if (!line.empty() && line[0] == '.') {
            fail("PIR directives are not accepted in asm { }, only Parrot op instructions and labels");
        }
        if (line.find('=') != std::string::npos) {
            fail("PIR assignment syntax is not accepted in asm { }; write the op form (e.g. 'set $I0, 5')");
        }
        fail("expected a Parrot op name");
    }
    if (nameEnd < line.size() && line[nameEnd] != ' ' && line[nameEnd] != '\t') {
        if (line[nameEnd] == '(' || line.find('=') != std::string::npos) {
            fail("PIR call and assignment syntax is not accepted in asm { }; write the op form");
        }
        fail("unexpected '" + std::string(1, line[nameEnd]) + "' after op name '" + name + "'");
    }
    std::string rest = line.substr(nameEnd);
    if (trim(rest).rfind("=", 0) == 0) {
        fail("PIR assignment syntax is not accepted in asm { }; write the op form (e.g. 'set $I0, 5')");
    }
    std::vector<Operand> ops = parseOperands(rest);

    bool knownName = false, knownFullName = false;
    std::set<size_t> counts;
    for (const auto &op : kOps) {
        if (name == op.name) {
            knownName = true;
            counts.insert(std::string(op.kinds).size());
        }
        if (name == op.fullName) knownFullName = true;
    }
    if (!knownName && !knownFullName) {
        fail("unknown Parrot op '" + name + "'");
    }

    const OpInfo *found = nullptr;
    if (knownFullName) {
        const OpInfo *op = byFullName().at(name);
        if (kindsMatch(*op, ops)) found = op;
    }
    if (!found) {
        const OpInfo *op = lookup(name, ops);
        if (op && kindsMatch(*op, ops)) found = op;
    }
    if (!found) {
        std::string revName = name;
        std::vector<Operand> revOps = ops;
        if (reverseCompare(revName, revOps)) {
            const OpInfo *op = lookup(revName, revOps);
            if (op && kindsMatch(*op, revOps)) found = op;
        }
    }
    if (!found) {
        std::vector<Operand> numOps = ops;
        if (coerceToNum(name, numOps)) {
            const OpInfo *op = lookup(name, numOps);
            if (op && kindsMatch(*op, numOps)) found = op;
        }
    }
    if (!found) {
        if (!knownFullName && !counts.count(ops.size())) {
            std::string list;
            for (size_t c : counts) list += (list.empty() ? "" : " or ") + std::to_string(c);
            fail("Parrot op '" + name + "' takes " + list + " operand" + (counts.size() == 1 && *counts.begin() == 1 ? "" : "s") +
                 ", not " + std::to_string(ops.size()));
        }
        if (const OpInfo *op = lookup(name, ops)) {
            std::string kinds = op->kinds;
            for (size_t i = 0; i < ops.size() && i < kinds.size(); i++) {
                if (kinds[i] == 'L' && !ops[i].isLabel) {
                    fail("operand " + std::to_string(i + 1) + " of Parrot op '" + name + "' must be a label, not '" +
                         ops[i].text + "'");
                }
                if (kinds[i] != 'L' && ops[i].isLabel) {
                    fail("'" + ops[i].text + "' is not a register or constant, and operand " + std::to_string(i + 1) +
                         " of Parrot op '" + name + "' is not a label");
                }
            }
        }
        for (const auto &o : ops) {
            if (o.isLabel) {
                bool labelPos = false;
                for (const auto &op : kOps) {
                    if (name == op.name && std::string(op.kinds).find('L') != std::string::npos) labelPos = true;
                }
                if (!labelPos) {
                    fail("'" + o.text + "' is not a register or constant, and Parrot op '" + name +
                         "' takes no label operand");
                }
            }
        }
        fail("no variant of Parrot op '" + name + "' takes (" + describe(ops) + ")");
    }
    for (const auto &o : ops) {
        if (o.isLabel) labelRefs.push_back(o.text);
    }
    return *found;
}

AsmBlock checkAsmBlock(const std::string &text, int firstLine) {
    AsmBlock block;
    std::istringstream in(text);
    std::string raw;
    int lineNo = firstLine;
    for (; std::getline(in, raw); lineNo++) {
        std::string line;
        char quote = 0;
        for (char c : raw) {
            if (quote) {
                if (c == quote) quote = 0;
            } else if (c == '\'' || c == '"') {
                quote = c;
            } else if (c == '#') {
                break;
            }
            line += c;
        }
        line = trim(line);
        if (line.empty()) continue;
        try {
            size_t i = 0;
            while (i < line.size() && isIdentChar(line[i])) i++;
            if (i > 0 && i < line.size() && line[i] == ':' && isIdentStart(line[0])) {
                std::string label = line.substr(0, i);
                if (isReservedLabel(label)) fail("label name '" + label + "' is reserved for rcc's generated code");
                block.definedLabels.push_back(label);
                line = trim(line.substr(i + 1));
                if (line.empty()) continue;
            }
            std::vector<std::string> refs;
            resolveInstruction(line, refs);
            for (const auto &r : refs) block.labelRefs.push_back({r, lineNo});
        } catch (const std::runtime_error &e) {
            throw std::runtime_error("line " + std::to_string(lineNo) + ": asm { ... }: " + e.what() + " in '" + trim(raw) +
                                     "'");
        }
    }
    return block;
}

}  // namespace rcc::parrotvm
