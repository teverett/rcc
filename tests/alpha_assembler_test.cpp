#include "codegen/alpha/AlphaAssembler.h"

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
    std::string got = rcc::assembleAlpha(asmText);
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleAlpha(asmText);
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

// Every entry of tests/isa/alpha.txt: `mnemonic | form | extension | example | word...`, where
// the example's own lines are separated by " | ".
int testManifest(const std::string &path) {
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
        std::vector<uint32_t> ws;
        std::istringstream wordStream(parts.back());
        std::string tok;
        while (wordStream >> tok) ws.push_back(static_cast<uint32_t>(std::stoul(tok, nullptr, 16)));
        expectWords(asmText, ws, "manifest '" + trim(raw) + "'");
        checked++;
    }
    require(checked > 700, "manifest had only " + std::to_string(checked) + " entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue/epilogue AlphaCodegen.cpp emits, checked against the standard encodings.
    expectWords("lda sp,-8(sp)\nstl fp,0(sp)\nstl ra,4(sp)\nbis sp,zero,fp\n",
                {0x23DEFFF8u, 0xB1FE0000u, 0xB35E0004u, 0x47DF040Fu}, "prologue");
    expectWords("jsr ra,(t12)\nret zero,(ra)\nret\n", {0x6B5B4000u, 0x6BFA8000u, 0x6BFA8001u}, "call/return");
}

void testAddressHalves() {
    // 0x00128000: low half 0x8000 sign-extends to -32768, so the high half is 0x13, not 0x12.
    expectWords("org 0x120000\nldah t0,x(zero)\nlda t0,x(t0)\norg 0x127FF8\nx:\n",
                {0x243F0013u, 0x20218000u}, "%hi/%lo with high adjust");
    expectWords("org 0x120000\nldah t0,x(zero)\nlda t0,x(t0)\ndw 0\nx:\n", {0x243F0012u, 0x2021000Cu, 0}, "%hi/%lo");
    expectWords("org 0x120000\nldq t1,x(t0)\nx:\n", {0xA4410004u}, "symbolic load displacement");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleAlphaObject("ldah t0,ext(zero)\nlda t0,ext(t0)\nldq t1,ext(t0)\n");
    require(obj.relocations.size() == 3, "expected three relocations against 'ext'");
    require(obj.relocations[0].type == rcc::kAlphaRelocHigh && obj.relocations[0].offset == 0, "ldah relocation");
    require(obj.relocations[1].type == rcc::kAlphaRelocLow && obj.relocations[1].offset == 4, "lda relocation");
    require(obj.relocations[2].type == rcc::kAlphaRelocLow && obj.relocations[2].offset == 8, "ldq relocation");
}

void testBranchRange() {
    expectWords("beq t0,L\nL:\n", {0xE4200000u}, "zero-distance branch");
    // `org` moves the base without resetting the offset, so L lands at org + 4.
    expectWords("br L\norg 0x3FFFFC\nL:\n", {0xC3EFFFFFu}, "branch at the top of the 21-bit range");
    expectError("br L\norg 0x400000\nL:\n", "out of 21-bit range", "branch past the 21-bit range");
}

void testRejections() {
    expectError("frob t0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("addiu t0,t1,4\n", "unknown instruction 'addiu'", "MIPS mnemonic");
    expectError("divq t0,t1,t2\n", "unknown instruction 'divq'", "no integer divide");
    expectError("ldb t0,0(t1)\n", "unknown instruction 'ldb'", "no signed byte load");
    expectError("hw_mfpr t0,0\n", "unknown instruction 'hw_mfpr'", "PAL-reserved opcode");
    expectError("addq t0,t1\n", "takes 3 operands", "too few operands");
    expectError("addq t0,t1,t2,t3\n", "takes 3 operands", "too many operands");
    expectError("addq t0,256,t2\n", "out of 0..255", "literal too large");
    expectError("addq t0,-1,t2\n", "out of 0..255", "negative literal");
    expectError("addq f0,t1,t2\n", "must be an integer register", "FP register in integer op");
    expectError("addt t0,f1,f2\n", "must be a floating-point register", "integer register in FP op");
    expectError("addq t0,8(t1),t2\n", "integer register or a 0..255 literal", "memory operand in operate");
    expectError("ldq t0,t1\n", "must be a memory operand", "register as memory operand");
    expectError("ldq t0,32768(t1)\n", "out of -32768..32767", "displacement too large");
    expectError("ldq t0,-32769(t1)\n", "out of -32768..32767", "displacement too small");
    expectError("ldq 5,0(t1)\n", "must be an integer register", "number as destination");
    expectError("addq r1,t1,t2\n", "must be an integer register", "bad register name");
    expectError("addq $32,t1,t2\n", "must be an integer register", "register number 32");
    expectError("cpys f32,f1,f2\n", "must be a floating-point register", "fp register number 32");
    expectError("sextb 7,t2\n", "must be an integer register", "sextb has no literal form");
    expectError("perr t0,5,t2\n", "must be an integer register", "perr has no literal form");
    expectError("jsr ra,t12\n", "must be '(reg)'", "jump target without parentheses");
    expectError("jsr ra,(t12),16384\n", "out of 0..16383", "jump hint too large");
    expectError("jmp\n", "needs a '(reg)' target", "jmp without target");
    expectError("beq t0,t1\n", "must be a label", "branch to a register");
    expectError("beq t0,undefined_label\n", "undefined symbol", "branch to an undefined label");
    expectError("fbeq t0,L\nL:\n", "must be a floating-point register", "integer register in FP branch");
    expectError("fetch 8(t1)\n", "takes no displacement", "fetch with displacement");
    expectError("mb t0\n", "takes 0 operands", "mb with operand");
    expectError("call_pal 0x40\n", "reserved", "reserved CALL_PAL function");
    expectError("call_pal 0xC0\n", "reserved", "reserved CALL_PAL function above 0xBF");
    expectError("addt/v f1,f2,f3\n", "qualifier 'v' isn't valid for 'addt'", "bad FP qualifier");
    expectError("cmpteq/d f1,f2,f3\n", "qualifier 'd' isn't valid for 'cmpteq'", "rounding on a compare");
    expectError("addf/m f1,f2,f3\n", "qualifier 'm' isn't valid for 'addf'", "IEEE rounding on VAX op");
    expectError("and/v t0,t1,t2\n", "qualifier 'v' isn't valid for 'and'", "qualifier on a logical op");
    expectError("mf_fpcr f1,f2,f3\n", "same register", "mf_fpcr with mixed registers");
    expectError("ldq t0,[t1]\n", "bracketed operands", "bracketed operand");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob t0\n__asmline 0\n", "line 42: asm { ... }: unknown instruction 'frob' in 'frob t0'",
                "error inside a mapped asm block");
    try {
        rcc::assembleAlpha("__asmline 7\nfrob t0\n__asmline 0\nfrob t1\n");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line 7:") != std::string::npos, "first mapped line");
    }
    try {
        rcc::assembleAlpha("__asmline 7\nnop\n__asmline 0\nfrob t1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/alpha.txt";
    try {
        int n = testManifest(manifest);
        testCodegenSequences();
        testAddressHalves();
        testObjectRelocations();
        testBranchRange();
        testRejections();
        testAsmLineMapping();
        std::cout << "alpha_assembler_test: all checks passed (" << n << " manifest entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "alpha_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
