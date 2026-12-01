#include "codegen/arm64/Arm64Assembler.h"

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
        for (int i = 0; i < 4; i++) s.push_back(static_cast<char>((w >> (8 * i)) & 0xFF));
    }
    return s;
}

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (size_t i = 0; i + 3 < bytes.size(); i += 4) {
        uint32_t w = 0;
        for (int b = 3; b >= 0; b--) w = (w << 8) | static_cast<uint8_t>(bytes[i + static_cast<size_t>(b)]);
        o << std::hex << "0x" << w << " ";
    }
    return o.str();
}

void expectWords(const std::string &asmText, const std::vector<uint32_t> &ws, const std::string &label) {
    std::string got = rcc::assembleArm64(asmText);
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleArm64(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos,
                label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but '" + asmText + "' assembled");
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

// Every entry of tests/isa/arm64.txt: `mnemonic | form | extension | A64 | example... | words`,
// where the example's own lines are separated by " | " and a reserved entry's last field is
// `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        std::string asmText;
        for (size_t i = 4; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        if (last.rfind("REJECT ", 0) == 0) {
            expectError(asmText, last.substr(7), "manifest '" + trim(raw) + "'");
            rejected++;
            continue;
        }
        std::vector<uint32_t> ws;
        std::istringstream wordStream(last);
        std::string tok;
        while (wordStream >> tok) ws.push_back(static_cast<uint32_t>(std::stoul(tok, nullptr, 16)));
        expectWords(asmText, ws, "manifest '" + trim(raw) + "'");
        checked++;
    }
    require(checked > 2000, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 80, "manifest had only " + std::to_string(rejected) + " reserved entries");
    return checked;
}

void testCodegenSequences() {
    // The entry sequence, prologue and frame access Arm64Codegen.cpp emits.
    expectWords("movz x9,0\nmovk x9,17408,lsl 16\nadd sp,x9,0\n", {0xD2800009u, 0xF2A88009u, 0x9100013Fu},
                "entry sequence");
    expectWords("sub sp,sp,16\nstind sp,x29\nadd x9,sp,8\nstind x9,x30\nadd x29,sp,0\n",
                {0xD10043FFu, 0xF90003FDu, 0x910023E9u, 0xF900013Eu, 0x910003FDu}, "prologue");
    expectWords("cmp w1,w0\ncset w0,lt\ncmp x0,xzr\ncset w0,eq\n", {0x6B00003Fu, 0x1A9FA7E0u, 0xEB1F001Fu, 0x1A9F17E0u},
                "compare and set");
    expectWords("movz x0,0x5678\nmovk x0,0x1234,lsl 16\nmovk x0,0x9abc,lsl 32\nmovk x0,0xdef0,lsl 48\n",
                {0xD28ACF00u, 0xF2A24680u, 0xF2D35780u, 0xF2FBDE00u}, "64-bit constant");
    expectWords("sub sp,sp,0x10000\n", {0xD14043FFu}, "frame larger than 4095 uses lsl 12");
}

// Extra operands used to be dropped silently, assembling a different instruction.
void testOperandsAreNotDropped() {
    expectWords("add x1,x2,x3,lsl 1\n", {0x8B030441u}, "shifted register keeps its shift");
    expectWords("add x0,sp,x1\n", {0x8B2163E0u}, "sp source picks the extended-register form");
    expectWords("sub sp,sp,x1\n", {0xCB2163FFu}, "sp destination picks the extended-register form");
    expectError("mov x0,x1,x2\n", "'mov' takes 'rd, rm | rd, imm'", "mov with a third operand");
    expectError("ret x0,x1\n", "'ret' takes '{xn}'", "ret with two operands");
    expectError("nop x0\n", "'nop' takes no operands", "nop with an operand");
}

void testLabelOperands() {
    expectWords("org 0x12340000\nmovz x0,x\nmovk x0,x,lsl 16\nx:\n", {0xD2800100u, 0xF2A24680u}, "movz/movk label halves");
    expectWords("k = 0x55\nmov x0,k\nmovz w1,k\n", {0xD2800AA0u, 0x52800AA1u}, "equate as immediate");
    expectWords("ldr x0,[x1+k]\nk = 8\n", {0xF9400420u}, "forward equate as offset");
    expectWords("adr x0,L\nL:\n", {0x10000020u}, "adr to the next instruction");
    expectWords("org 0x40080ff8\nadrp x3,L\nnop\nL:\n", {0xB0000003u, 0xD503201Fu}, "adrp into the next page");
    expectWords("addlo x1,x1,s\ns = 0x12345abc\n", {0x912AF021u}, "addlo takes the low 12 bits");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleArm64Object("movz x0,ext\nmovk x0,ext,lsl 16\nbl fn\nb local\nlocal:\n");
    require(obj.relocations.size() == 3, "expected three relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kArm64RelocMovZLo && obj.relocations[0].offset == 0, "movz relocation");
    require(obj.relocations[1].type == rcc::kArm64RelocMovKHi && obj.relocations[1].offset == 4, "movk relocation");
    require(obj.relocations[2].type == rcc::kArm64RelocRel26 && obj.relocations[2].offset == 8, "bl relocation");

    rcc::ObjectFile local = rcc::assembleArm64Object("movz x0,here\nmovk x0,here,lsl 16\nhere:\n");
    require(local.relocations.size() == 2 && local.relocations[0].symbolName == "..",
            "a same-file address gets base-shift relocations");

    rcc::ObjectFile darwin = rcc::assembleArm64Object("adrp x0,g\naddlo x0,x0,g\nbl f\n", true);
    require(darwin.relocations.size() == 3, "darwin relocations");
    require(darwin.relocations[0].type == rcc::kArm64DarwinRelocPage21, "adrp page relocation");
    require(darwin.relocations[1].type == rcc::kArm64DarwinRelocPageoff12, "addlo page-offset relocation");
    require(darwin.relocations[2].type == rcc::kArm64DarwinRelocBranch26, "darwin branch relocation");

    bool threw = false;
    try {
        rcc::assembleArm64Object("cbz x0,ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("PC-relative reference to external symbol 'ext'") != std::string::npos;
    }
    require(threw, "a cbz to an external symbol must be rejected");
    threw = false;
    try {
        rcc::assembleArm64Object("movk x0,ext,lsl 32\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("needs a relocation") != std::string::npos;
    }
    require(threw, "a label chunk with no relocation kind must be rejected in object mode");
    threw = false;
    try {
        rcc::assembleArm64Object("add x0,x0,here\nhere:\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("needs a relocation") != std::string::npos;
    }
    require(threw, "an address as an add immediate must be rejected in object mode");
}

void testBranchRange() {
    expectWords("L: b L\n", {0x14000000u}, "self branch");
    expectWords("b L\norg 0x7fffff8\nL:\n", {0x15FFFFFFu}, "branch at the top of the 26-bit range");
    expectError("b L\norg 0x7fffffc\nL:\n", "out of 26-bit range", "branch past the 26-bit range");
    expectWords("L: nop\norg 0xffffc\nb.eq L\n", {0xD503201Fu, 0x54800000u}, "b.cond at the bottom of its range");
    expectError("L: nop\norg 0x100000\nb.eq L\n", "out of 19-bit range", "b.cond past its range");
    expectError("b L\ndb 0\nL:\n", "isn't word-aligned", "unaligned branch target");
    expectError("ldr x0,L\ndb 0\nL:\n", "isn't word-aligned", "unaligned literal");
}

void testRejections() {
    expectError("frob x0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("add x0,x1\n", "'add' takes 'rd, rn, rm", "too few operands");
    expectError("add x0,x1,x2,lsl 1,x3\n", "'add' takes 'rd, rn, rm", "too many operands");
    expectError("add x0,w1,x2\n", "must be a 64-bit register", "mixed register widths");
    expectError("add x31,x1,x2\n", "must be a register", "x31 isn't a register");
    expectError("add x0,x1,[x2]\n", "'add' operand 3 must be immediate", "bracketed operand");
    expectError("and x0,x1,0x1234\n", "can't be encoded as a logical (bitmask) immediate", "bitmask");
    expectError("movz x0,1,lsl 12\n", "shift must be 0, 16, 32 or 48", "movz shift");
    expectError("ldr x0,[x1 8]\n", "expected '+' or '-' after the base register", "missing offset sign");
    expectError("ldr x0,[8]\n", "must start with a base register", "address without base");
    expectError("ldr x0,[x1+8],8\n", "can't also have an offset", "pre and post offset");
    expectError("ldr x0,xb [x1]\n", "unknown address prefix 'xb'", "bad address prefix");
    expectError("ldr x0,[x1-x2]\n", "can't be subtracted", "subtracted index");
    expectError("ldr x0,wb [x1+x2]\n", "can't be written back", "register writeback");
    expectError("stxr w0,x1,[x2+8]\n", "plain '[xn]' address", "exclusive offset");
    expectError("cset w0,xx\n", "must be a condition", "bad condition");
    expectError("msr spsel,16\n", "out of range 0..15", "spsel immediate");
    expectError("sys 8,c7,c5,0\n", "op1 8 is out of range 0..7", "sys op1");
    expectError("sys 0,c16,c5,0\n", "a control register name c0-c15", "sys crn");
    expectError("tlbi vae1\n", "needs a register operand", "tlbi without register");
    expectError("tlbi vmalle1,x0\n", "takes no register operand", "tlbi with register");
    expectError("b x0\n", "must be a label", "branch to register");
    expectError("b nowhere\n", "undefined symbol 'nowhere'", "undefined label");
    expectError("add x0,x1,x2,lsl\n", "needs a shift amount", "shift without amount");
    expectError("times (2) nop\n", "'times' isn't part of this target's dialect", "times");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob x0\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob x0'", "error inside a mapped asm block");
    expectError("__asmline 7\n\nldr x0,[x1,4]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    try {
        rcc::assembleArm64("__asmline 7\nnop\n__asmline 0\nfrob x1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/arm64.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testOperandsAreNotDropped();
        testLabelOperands();
        testObjectRelocations();
        testBranchRange();
        testRejections();
        testAsmLineMapping();
        std::cout << "arm64_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " reserved encodings rejected)\n";
    } catch (const std::exception &e) {
        std::cerr << "arm64_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
