#include "codegen/sparc/SparcAssembler.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::string words(const std::vector<uint32_t> &ws) {
    std::string s;
    for (uint32_t w : ws) {
        for (int i = 3; i >= 0; i--) s.push_back(static_cast<char>((w >> (8 * i)) & 0xFF));
    }
    return s;
}

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (size_t i = 0; i + 3 < bytes.size(); i += 4) {
        uint32_t w = 0;
        for (size_t b = 0; b < 4; b++) w = (w << 8) | static_cast<uint8_t>(bytes[i + b]);
        o << std::hex << "0x" << w << " ";
    }
    return o.str();
}

void expectWords(const std::string &asmText, const std::vector<uint32_t> &ws, const std::string &label) {
    std::string got;
    try {
        got = rcc::assembleSparc(asmText);
    } catch (const std::runtime_error &e) {
        throw std::runtime_error(label + ": " + e.what());
    }
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleSparc(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos,
                label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but '" + asmText + "' assembled");
}

void expectObjectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleSparcObject(asmText);
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find(needle) != std::string::npos,
                label + ": error '" + std::string(e.what()) + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error");
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t");
    size_t e = s.find_last_not_of(" \t\r");
    return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}

std::vector<std::string> split(const std::string &s, const std::string &sep) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t next = s.find(sep, pos);
        out.push_back(s.substr(pos, next == std::string::npos ? std::string::npos : next - pos));
        if (next == std::string::npos) break;
        pos = next + sep.size();
    }
    return out;
}

// Every entry of tests/isa/sparc.txt: `mnemonic | form | isa | example... | words` or
// `... | REJECT text`, where the example's own lines are separated by " | ".
int testManifest(const std::string &path, int *rejects) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    std::string failures;
    while (std::getline(in, raw)) {
        try {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 5, "malformed manifest line: " + raw);
        std::string asmText;
        for (size_t i = 3; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        if (last.rfind("REJECT ", 0) == 0) {
            expectError(asmText, last.substr(7), "manifest '" + trim(raw) + "'");
            (*rejects)++;
            continue;
        }
        std::vector<uint32_t> ws;
        std::istringstream wordStream(last);
        std::string tok;
        while (wordStream >> tok) ws.push_back(static_cast<uint32_t>(std::stoul(tok, nullptr, 16)));
        expectWords(asmText, ws, "manifest '" + trim(raw) + "'");
        checked++;
        } catch (const std::runtime_error &e) {
            failures += std::string("\n  ") + e.what();
        }
    }
    require(failures.empty(), "manifest mismatches:" + failures);
    require(checked > 600, "manifest had only " + std::to_string(checked) + " entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue SparcCodegen.cpp emits: push lr and fp, then fp = sp.
    expectWords("sub sp,4,sp\nstind sp,lr\nsub sp,4,sp\nstind sp,fp\nor g0,sp,fp\n",
                {0x9C23A004u, 0xDE23A000u, 0x9C23A004u, 0xD623A000u, 0x9610000Eu}, "prologue");
    // The epilogue, ending in retl and its explicit delay-slot nop.
    expectWords("add fp,4,t2\nldind t2,t3\nldind fp,t2\nadd fp,8,sp\nor g0,t3,lr\nor g0,t2,fp\nretl\nnop\n",
                {0x9402E004u, 0xE002A000u, 0xD402E000u, 0x9C02E008u, 0x9E100010u, 0x9610000Au, 0x81C3E008u,
                 0x01000000u},
                "epilogue");
    expectWords("ld [%o6+4],%o0\nldind sp,t0,4\n", {0xD003A004u, 0xD003A004u}, "dialect load matches ld");
    // The divide sequence: WRY then the three instructions its delayed write needs.
    expectWords("wr t2,g0,%y\nnop\nnop\nnop\nsdiv t1,t0,t0\n",
                {0x81828000u, 0x01000000u, 0x01000000u, 0x01000000u, 0x907A4008u}, "signed divide");
}

void testAddressHalves() {
    expectWords("org 0x123453FC\nsethi %hi(x),%o0\nor %o0,%lo(x),%o0\nx:\n", {0x11048D15u, 0x90122004u},
                "hi/lo across a 1 KB boundary");
    expectWords("K = 0x234\nsethi %hi(K),%o0\nor %o0,%lo(K),%o0\nadd %o1,K,%o1\n",
                {0x11000000u, 0x90122234u, 0x92026234u}, "equates are constants");
    expectWords("ld [%o1+K],%o0\nK = 8\n", {0xD0026008u}, "forward equate displacement");
    expectWords("org 0x4000\nld [%g1+%lo(x)],%o0\nx:\n", {0xD0006004u}, "%lo in a load displacement");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleSparcObject(
        "sethi %hi(ext),%o0\nor %o0,%lo(ext),%o0\ncall ext\nnop\ndw ext\nL: ba L\nnop\nset L,%g1\n");
    require(obj.relocations.size() == 6, "expected six relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kSparcRelocHi && obj.relocations[0].offset == 0, "sethi relocation");
    require(obj.relocations[1].type == rcc::kSparcRelocLo && obj.relocations[1].offset == 4, "or relocation");
    require(obj.relocations[2].type == rcc::kSparcRelocCall && obj.relocations[2].offset == 8, "call relocation");
    require(obj.relocations[3].type == rcc::kSparcRelocAbs32 && obj.relocations[3].offset == 16, "dw relocation");
    require(obj.relocations[4].type == rcc::kSparcRelocHi && obj.relocations[4].symbolName == "..",
            "a local set gets a base relocation");
    require(obj.relocations[5].type == rcc::kSparcRelocLo && obj.relocations[5].offset == 32, "set's or half");
    // A call's constant offset from an external symbol stays in the instruction word.
    rcc::ObjectFile off = rcc::assembleSparcObject("call ext+8\nnop\n");
    require(off.textBytes.size() == 8 && off.textBytes[3] == 2, "call ext+8 keeps its 2-word offset");
    rcc::ObjectFile eq = rcc::assembleSparcObject("K = 4\nsethi %hi(K),%o0\nor %o0,%lo(K),%o0\n");
    require(eq.relocations.empty(), "an equate operand needs no relocation");
    for (const auto &s : eq.symbols) require(s.name != "K", "an equate isn't exported as an address symbol");
    expectObjectError("sethi %hi(ext),%o0\nadd %o0,4,%o0\n", "must be immediately followed by an instruction using",
                      "an unpaired sethi in an object file");
    expectObjectError("sethi %hi(ext),%o0\nL: or %o0,%lo(ext),%o0\n", "must be immediately followed",
                      "a label between sethi and its %lo breaks the pair");
    expectObjectError("be ext\nnop\n", "must be defined in the same object", "a branch to another object");
}

void testBranchRange() {
    expectWords("ba L\nL:\n", {0x10800001u}, "branch to the next word");
    // `org` moves the base without resetting the offset, so L lands at org + 4.
    expectWords("ba L\norg 0x7FFFF8\nL:\n", {0x109FFFFFu}, "branch at the top of the 22-bit range");
    expectError("ba L\norg 0x7FFFFC\nL:\n", "out of 22-bit branch range", "branch past the range");
    expectWords("L:\norg 0x800000\nba L\n", {0x10A00000u}, "branch at the bottom of the range");
    expectWords("call L\norg 0x7FFFFFF8\nL:\n", {0x5FFFFFFFu}, "call reaches far beyond a branch's range");
}

void testDelaySlots() {
    // The word after a transfer is its delay slot; the assembler never inserts or moves anything.
    expectWords("be L\nadd %o0,1,%o0\nL:\n", {0x02800002u, 0x90022001u}, "slot instruction kept in place");
    expectWords("retl\nmov %o1,%o0\n", {0x81C3E008u, 0x90100009u}, "retl delay slot");
    expectWords("ba,a L\nadd %o0,1,%o0\nL:\n", {0x30800002u, 0x90022001u}, "annulled branch");
    expectError("call f\nretl\nf:\n", "'retl' in the delay slot of 'call'", "jump in a call's slot");
    expectError("bne L\nL: ba L\n", "in the delay slot of 'bne'", "a label doesn't end the slot");
    expectWords("ta 1\nba L\nnop\nL:\n", {0x91D02001u, 0x10800002u, 0x01000000u}, "Ticc has no delay slot");
    expectWords("set 5,%o0\nL: ba L\nset 5,%o0\n", {0x90102005u, 0x10800000u, 0x90102005u},
                "one-word set fills a delay slot");
}

void testRegisterNames() {
    expectWords("add %r0,%r8,%r16\nadd %g0,%o0,%l0\nadd g0,t0,t3\n", {0xA0000008u, 0xA0000008u, 0xA0000008u},
                "register spellings");
    expectWords("add %sp,%fp,%i7\nadd sp,lr,fp\n", {0xBE03801Eu, 0x9603800Fu},
                "%sp/%fp versus the dialect's sp/fp");
    expectError("add %o1,%o2,%o08\n", "unknown register '%o08'", "leading-zero register number");
    expectError("x: nop\nx: nop\n", "label 'x' is defined twice", "duplicate label");
    expectError("K = 1\nK = 2\n", "symbol 'K' is defined twice", "duplicate equate");
    expectError("%o1: nop\n", "is a register name", "register name as a label");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob %o1\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob %o1'", "error inside a mapped asm block");
    expectError("__asmline 7\nadd %o1,70000,%o2\n__asmline 0\n", "line 7: asm { ... }: 'add' immediate 70000",
                "range error inside a mapped asm block");
    try {
        rcc::assembleSparc("__asmline 7\nnop\n__asmline 0\nfrob %o1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/sparc.txt";
    try {
        int rejects = 0;
        int n = testManifest(manifest, &rejects);
        testCodegenSequences();
        testAddressHalves();
        testObjectRelocations();
        testBranchRange();
        testDelaySlots();
        testRegisterNames();
        testAsmLineMapping();
        std::cout << "sparc_assembler_test: all checks passed (" << n << " manifest encodings, " << rejects
                  << " rejections)\n";
    } catch (const std::exception &e) {
        std::cerr << "sparc_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
