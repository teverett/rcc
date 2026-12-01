#include "codegen/powerpc/PowerPCAssembler.h"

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
        got = rcc::assemblePowerPC(asmText);
    } catch (const std::runtime_error &e) {
        throw std::runtime_error(label + ": " + e.what());
    }
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assemblePowerPC(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but '" + asmText + "' assembled");
}

void expectObjectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assemblePowerPCObject(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error in object mode");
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

// Every entry of tests/isa/powerpc.txt: `mnemonic | form | isa | example... | words` or
// `... | REJECT text`, where the example's own lines are separated by " | ".
int testManifest(const std::string &path, int *rejects) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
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
    }
    require(checked > 700, "manifest had only " + std::to_string(checked) + " entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue and epilogue PowerPCCodegen.cpp emits.
    expectWords("mflr r0\naddi sp,sp,-4\nstind sp,r0\naddi sp,sp,-4\nstind sp,fp\nor fp,sp,sp\n",
                {0x7C0802A6u, 0x3821FFFCu, 0x90010000u, 0x3821FFFCu, 0x93E10000u, 0x7C3F0B78u}, "prologue");
    expectWords("ldind fp,t2\naddi sp,fp,4\nldind sp,r0\naddi sp,sp,4\nmtlr r0\nor fp,t2,t2\nblr\n",
                {0x80BF0000u, 0x383F0004u, 0x80010000u, 0x38210004u, 0x7C0803A6u, 0x7CBF2B78u, 0x4E800020u},
                "epilogue");
    expectWords("lwz t0,4(sp)\nldindd sp,t0,4\n", {0x80610004u, 0x80610004u}, "dialect load matches lwz");
    expectWords("mtctr t0\nbctrl\n", {0x7C6903A6u, 0x4E800421u}, "indirect call");
}

void testAddressHalves() {
    // ori zero-extends, so the upper half is never adjusted for a set bit 15 in the lower half.
    expectWords("org 0x10007FF8\nlis t2,x\nori t2,t2,x\nx:\n", {0x3CA01000u, 0x60A58000u}, "hi/lo at bit 15");
    expectWords("K = 0x1234\nlis t0,K\nori t0,t0,K\naddi t1,t1,K\n", {0x3C601234u, 0x60631234u, 0x38841234u},
                "equates are constants");
    expectWords("lwz t0,K(t1)\nK = 8\n", {0x80640008u}, "forward equate displacement");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assemblePowerPCObject("lis t0,ext\nori t0,t0,ext\nbl ext\ndw ext\nL: lis t1,L\nori t1,t1,L\n");
    require(obj.relocations.size() == 6, "expected six relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kPowerPCRelocHi && obj.relocations[0].offset == 0, "lis relocation");
    require(obj.relocations[1].type == rcc::kPowerPCRelocLo && obj.relocations[1].offset == 4, "ori relocation");
    require(obj.relocations[2].type == rcc::kPowerPCRelocBranch && obj.relocations[2].offset == 8, "bl relocation");
    require(obj.relocations[3].type == rcc::kPowerPCRelocAbs32 && obj.relocations[3].offset == 12, "dw relocation");
    require(obj.relocations[4].symbolName == ".." && obj.relocations[5].symbolName == "..",
            "a local address gets a base relocation");

    // The addend of a cross-object branch stays in the LI field for the linker to add.
    rcc::ObjectFile addend = rcc::assemblePowerPCObject("bl ext+8\nb ext-4\n");
    require(addend.relocations.size() == 2, "two branch relocations");
    auto word = [&](size_t at) {
        uint32_t w = 0;
        for (size_t i = 0; i < 4; i++) w = (w << 8) | addend.textBytes[at + i];
        return w;
    };
    require(word(0) == 0x48000009u, "bl ext+8 keeps its addend");
    require(word(4) == 0x4BFFFFFCu, "b ext-4 keeps its addend");

    rcc::ObjectFile eq = rcc::assemblePowerPCObject("K = 4\nlis t0,K\nori t0,t0,K\n");
    require(eq.relocations.empty(), "an equate operand needs no relocation");
    for (const auto &s : eq.symbols) require(s.name != "K", "an equate isn't exported as an address symbol");

    expectObjectError("lis t0,ext\naddi t0,t0,4\n", "must be immediately followed by its 'ori'", "unpaired lis");
    expectObjectError("lis t0,ext\nori t1,t1,ext\n", "must directly follow the 'lis'", "lis/ori on different registers");
    expectObjectError("ori t0,t0,ext\n", "must directly follow the 'lis'", "ori without lis");
    expectObjectError("beq ext\n", "must be defined in the same file", "conditional branch to another object");
    expectObjectError("ba L\nL:\n", "absolute branch", "absolute branch to a relocatable label");
    expectObjectError("addi t0,t0,ext\n", "needs a numeric constant", "address in an immediate field");
}

void testBranchRange() {
    expectWords("beq L\nL:\n", {0x41820004u}, "short forward branch");
    // `org` moves the base without resetting the offset, so L lands at org + 4.
    expectWords("beq L\norg 0x7FF8\nL:\n", {0x41827FFCu}, "branch at the top of the 16-bit range");
    expectError("beq L\norg 0x7FFC\nL:\n", "out of 16-bit branch range", "branch past the range");
    expectWords("L:\norg 0x8000\nbne L\n", {0x40828000u}, "branch at the bottom of the range");
    expectWords("b L\norg 0x1FFFFF8\nL:\n", {0x49FFFFFCu}, "I-form at the top of its range");
    expectError("beq L\nL2: db 1\nL:\n", "isn't word-aligned", "misaligned branch target");
    expectError("bca 4,2,0x8000\n", "out of the absolute 16-bit range", "absolute bc past its range");
}

void testRegisterNames() {
    expectWords("add r3,r4,r5\nadd t0,t1,t2\nor fp,sp,sp\n", {0x7C642A14u, 0x7C642A14u, 0x7C3F0B78u},
                "register spellings");
    expectError("add r3,r4,r05\n", "must be a general-purpose register", "leading-zero register number");
    expectError("cmpw cr8,r3,r4\n", "unknown register 'cr8'", "condition field out of range");
    expectError("fadd f1,f2,f99\n", "unknown register 'f99'", "FP register out of range");
    expectError("x: nop\nx: nop\n", "duplicate label 'x'", "duplicate label");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob r3\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob r3'", "error inside a mapped asm block");
    expectError("__asmline 7\naddi r3,r4,70000\n__asmline 0\n", "line 7: asm { ... }: 'addi' immediate 70000",
                "range error inside a mapped asm block");
    try {
        rcc::assemblePowerPC("__asmline 7\nnop\n__asmline 0\nfrob r3\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/powerpc.txt";
    try {
        int rejects = 0;
        int n = testManifest(manifest, &rejects);
        testCodegenSequences();
        testAddressHalves();
        testObjectRelocations();
        testBranchRange();
        testRegisterNames();
        testAsmLineMapping();
        std::cout << "powerpc_assembler_test: all checks passed (" << n << " manifest encodings, " << rejects
                  << " rejections)\n";
    } catch (const std::exception &e) {
        std::cerr << "powerpc_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
