// Checks ParrotVmAsm's op resolution against tests/isa/parrotvm.txt: every `asm` entry's example
// must resolve to exactly that variant (full name and opcode number), every `no-asm` entry must
// take a PMC-constant operand, and the op table must hold exactly the manifest's variants. Then
// checks IMCC's operand rewrites and the instructions that must be rejected.
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "codegen/parrotvm/ParrotVmAsm.h"

namespace pv = rcc::parrotvm;

namespace {

int failures = 0;
int passes = 0;

void fail(const std::string &msg) {
    std::cerr << "FAIL " << msg << '\n';
    failures++;
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> splitBar(const std::string &line) {
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string f;
    while (std::getline(ss, f, '|')) out.push_back(trim(f));
    return out;
}

void expectResolves(const std::string &text, const std::string &fullName) {
    std::vector<std::string> refs;
    try {
        const pv::OpInfo &op = pv::resolveInstruction(text, refs);
        if (op.fullName != fullName) {
            fail("'" + text + "' resolved to " + op.fullName + ", expected " + fullName);
            return;
        }
        passes++;
    } catch (const std::runtime_error &e) {
        fail("'" + text + "' rejected: " + e.what());
    }
}

void expectRejected(const std::string &text, const std::string &needle) {
    std::vector<std::string> refs;
    try {
        const pv::OpInfo &op = pv::resolveInstruction(text, refs);
        fail("'" + text + "' accepted as " + op.fullName + ", expected an error containing '" + needle + "'");
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        if (msg.find(needle) == std::string::npos) {
            fail("'" + text + "' error '" + msg + "' does not contain '" + needle + "'");
            return;
        }
        passes++;
    }
}

void expectBlockRejected(const std::string &text, int firstLine, const std::string &needle) {
    try {
        pv::checkAsmBlock(text, firstLine);
        fail("block '" + text + "' accepted, expected '" + needle + "'");
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        if (msg.find(needle) == std::string::npos) {
            fail("block error '" + msg + "' does not contain '" + needle + "'");
            return;
        }
        passes++;
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string path = argc > 1 ? argv[1] : "tests/isa/parrotvm.txt";
    std::ifstream in(path);
    if (!in) {
        std::cerr << "cannot open " << path << '\n';
        return 1;
    }

    std::map<std::string, const pv::OpInfo *> table;
    for (const auto &op : pv::opTable()) table[op.fullName] = &op;

    std::map<std::string, bool> seen;
    int asmRows = 0, noAsmRows = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f = splitBar(line);
        if (f.size() != 5) {
            fail("malformed manifest line: " + line);
            continue;
        }
        const std::string &full = f[0];
        int number = std::stoi(f[1]);
        seen[full] = true;
        auto it = table.find(full);
        if (it == table.end()) {
            fail(full + " is in the manifest but not in ParrotOpTable.inc");
            continue;
        }
        if (it->second->number != number) {
            fail(full + " is op " + std::to_string(it->second->number) + ", manifest says " + f[1]);
            continue;
        }
        if (f[4] == "asm") {
            asmRows++;
            std::string text = f[3];
            std::vector<std::string> refs;
            try {
                const pv::OpInfo &op = pv::resolveInstruction(text, refs);
                if (op.fullName != full || op.number != number) {
                    fail("'" + text + "' resolved to " + op.fullName + " (" + std::to_string(op.number) + "), expected " +
                         full + " (" + f[1] + ")");
                } else {
                    passes++;
                }
            } catch (const std::runtime_error &e) {
                fail("'" + text + "' (" + full + ") rejected: " + e.what());
            }
            // The full name itself is also accepted as the op name, as IMCC allows.
            size_t sp = text.find(' ');
            std::string byFullName = full + (sp == std::string::npos ? "" : text.substr(sp));
            expectResolves(byFullName, full);
        } else if (f[4].rfind("no-asm:", 0) == 0) {
            noAsmRows++;
            if (std::string(it->second->kinds).find('p') == std::string::npos) {
                fail(full + " is listed no-asm but has no PMC-constant operand");
            } else {
                passes++;
            }
        } else {
            fail("unknown status '" + f[4] + "' for " + full);
        }
    }
    for (const auto &[name, op] : table) {
        if (!seen.count(name)) fail(name + " is in ParrotOpTable.inc but not in the manifest");
    }
    if (asmRows + noAsmRows != static_cast<int>(table.size())) {
        fail("manifest has " + std::to_string(asmRows + noAsmRows) + " rows, op table has " +
             std::to_string(table.size()));
    }

    // IMCC's operand rewrites (compilers/imcc/parser_util.c).
    expectResolves("isgt $I0, $I1, $I2", "islt_i_i_i");
    expectResolves("isge $I0, $I1, 4", "isle_i_ic_i");
    expectResolves("gt $I1, 3, target", "lt_ic_i_ic");
    expectResolves("add $N0, $N1, 2", "add_n_n_nc");
    expectResolves("add $N0, $I1, $N2", "add_n_n_n");
    expectResolves("neg $N0, $I1", "neg_n_n");
    expectResolves("set $I0, 0x7FFFFFFFFFFFFFFF", "set_i_ic");
    expectResolves("set $I0, -9223372036854775808", "set_i_ic");
    expectResolves("set $I0, 0b101", "set_i_ic");
    expectResolves("set $N0, 1e3", "set_n_nc");
    expectResolves("set $S0, \"a, \\\"b\\\"\"", "set_s_sc");
    expectResolves("set $I0, mem[$I1]", "set_i_p_ki");
    expectResolves("set mem[2], 5", "set_p_kic_ic");
    expectResolves("set $P0, $P1['key']", "set_p_p_kc");
    expectResolves("set $P0, $P1[1;2]", "set_p_p_kc");
    expectResolves("set $P0, $P1[$P2]", "set_p_p_k");

    expectRejected("frobnicate $I0", "unknown Parrot op 'frobnicate'");
    expectRejected("add_i $I0, $I1, $I2", "unknown Parrot op 'add_i'");
    expectRejected("mov eax, 1", "unknown Parrot op 'mov'");
    expectRejected("rand $I0", "unknown Parrot op 'rand'");
    expectRejected("add $I0, $S1, 2", "no variant of Parrot op 'add' takes (int register, string register, int constant)");
    expectRejected("add $I0, 1, 2", "no variant of Parrot op 'add'");
    expectRejected("add_i_i_ic $I0, $I1, $I2", "no variant of Parrot op 'add_i_i_ic'");
    expectRejected("add $I0, $I1, $I2, $I3", "takes 2 or 3 operands, not 4");
    expectRejected("exit", "takes 1 operand, not 0");
    expectRejected("set $X0, 1", "'$X0' is not a valid register name");
    expectRejected("set $I, 1", "'$I' is not a valid register name");
    expectRejected("set I0, 1", "'I0' is a PASM register name");
    expectRejected("set $I1000, 1", "register '$I1000' is out of range");
    expectRejected("set $P999999, 1", "register '$P999999' is out of range");
    expectRejected("set $I0, 9223372036854775808", "does not fit Parrot's 64-bit INTVAL");
    expectRejected("set $I0, -9223372036854775809", "does not fit Parrot's 64-bit INTVAL");
    expectRejected("set $I0, 0x10000000000000000", "does not fit Parrot's 64-bit INTVAL");
    expectRejected("set $I0, 12abc", "invalid numeric constant '12abc'");
    expectRejected("set $I0, nowhere", "operand 2 of Parrot op 'set' is not a label");
    expectRejected("branch 7", "operand 1 of Parrot op 'branch' must be a label");
    expectRejected("add $I0, there, 1", "is not a register or constant");
    expectRejected("set $I0, mem[1.5]", "a key cannot be a float");
    expectRejected("set $I0, $I1[0]", "only a PMC register can be indexed with a key");
    expectRejected("say 'oops", "unterminated string constant");
    expectRejected("set $I0, mem[1", "unbalanced '['");
    expectRejected("set $I0,", "empty operand");
    expectRejected("$I0 = 5", "PIR assignment syntax is not accepted");
    expectRejected("set = 5", "PIR assignment syntax is not accepted");
    expectRejected("foo($I0)", "PIR call and assignment syntax is not accepted");
    expectRejected(".local int x", "PIR directives are not accepted");
    expectRejected("branch rcc_L3", "reserved for rcc's generated code");

    expectBlockRejected("noop\n\n  bogus $I0\n", 20, "line 22: asm { ... }: unknown Parrot op 'bogus' in 'bogus $I0'");
    expectBlockRejected(" mem: noop", 4, "line 4: asm { ... }: label name 'mem' is reserved");
    try {
        pv::AsmBlock b = pv::checkAsmBlock("top: inc $I0  # count\n  lt $I0, 10, top\n  say '#'", 7);
        if (b.definedLabels.size() != 1 || b.definedLabels[0] != "top" || b.labelRefs.size() != 1 ||
            b.labelRefs[0].first != "top" || b.labelRefs[0].second != 8) {
            fail("checkAsmBlock labels/line numbers wrong");
        } else {
            passes++;
        }
    } catch (const std::runtime_error &e) {
        fail(std::string("valid block rejected: ") + e.what());
    }

    std::cout << passes << " passed (" << asmRows << " asm manifest entries, " << noAsmRows << " no-asm)\n";
    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    return 0;
}
