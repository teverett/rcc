#include "codegen/mips/MipsAssembler.h"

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
    std::string got = rcc::assembleMips(asmText);
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleMips(asmText);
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

// Every entry of tests/isa/mips.txt: `mnemonic | form | isa | example... | words` or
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
    require(checked > 250, "manifest had only " + std::to_string(checked) + " entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue/epilogue MipsCodegen.cpp emits.
    expectWords("addiu sp,sp,-4\nstind sp,ra\naddiu sp,sp,-4\nstind sp,fp\naddu fp,sp,zero\n",
                {0x27BDFFFCu, 0xAFBF0000u, 0x27BDFFFCu, 0xAFBE0000u, 0x03A0F021u}, "prologue");
    expectWords("addu sp,fp,zero\nldind sp,at\naddiu sp,sp,4\nldind sp,ra\naddiu sp,sp,4\naddu fp,at,zero\njr ra\nnop\n",
                {0x03C0E821u, 0x8FA10000u, 0x27BD0004u, 0x8FBF0000u, 0x27BD0004u, 0x0020F021u, 0x03E00008u, 0},
                "epilogue");
    expectWords("lw t0,4(sp)\nldind sp,t0,4\n", {0x8FA80004u, 0x8FA80004u}, "dialect load matches lw");
}

void testAddressHalves() {
    // ORI zero-extends, so the high half is never adjusted for a set bit 15 in the low half.
    expectWords("org 0x80017FF8\nlui t0,x\nori t0,t0,x\nx:\n", {0x3C088001u, 0x35088000u}, "hi/lo at bit 15");
    expectWords("K = 0x1234\nlui t0,K\nori t0,t0,K\naddiu t1,t1,K\n", {0x3C081234u, 0x35081234u, 0x25291234u},
                "equates are constants");
    expectWords("org 0x80010000\nlw t0,K(t1)\nK = 8\n", {0x8D280008u}, "forward equate displacement");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleMipsObject("la t0,ext\njal ext\nnop\ndw ext\nL: j L\nnop\n");
    require(obj.relocations.size() == 5, "expected five relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kMipsRelocHi && obj.relocations[0].offset == 0, "lui relocation");
    require(obj.relocations[1].type == rcc::kMipsRelocLo && obj.relocations[1].offset == 4, "ori relocation");
    require(obj.relocations[2].type == rcc::kMipsRelocJump && obj.relocations[2].offset == 8, "jal relocation");
    require(obj.relocations[3].type == rcc::kMipsRelocAbs32 && obj.relocations[3].offset == 16, "dw relocation");
    require(obj.relocations[4].type == rcc::kMipsRelocJump && obj.relocations[4].symbolName == "..",
            "local j gets a base relocation");
    rcc::ObjectFile eq = rcc::assembleMipsObject("K = 4\nlui t0,K\nori t0,t0,K\n");
    require(eq.relocations.empty(), "an equate operand needs no relocation");
    for (const auto &s : eq.symbols) require(s.name != "K", "an equate isn't exported as an address symbol");
    bool threw = false;
    try {
        rcc::assembleMipsObject("lui t0,ext\naddiu t0,t0,4\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("must be immediately followed by 'ori") != std::string::npos;
    }
    require(threw, "an unpaired lui in an object file must be rejected");
    threw = false;
    try {
        rcc::assembleMipsObject("beq t0,t1,ext\nnop\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("must be defined in the same object") != std::string::npos;
    }
    require(threw, "a branch to another object must be rejected");
}

void testBranchRange() {
    expectWords("beq t0,t1,L\nL:\n", {0x11090000u}, "zero-distance branch");
    // `org` moves the base without resetting the offset, so L lands at org + 4.
    expectWords("beq t0,t1,L\norg 0x1FFFC\nL:\n", {0x11097FFFu}, "branch at the top of the 16-bit range");
    expectError("beq t0,t1,L\norg 0x20000\nL:\n", "out of 16-bit branch range", "branch past the range");
    expectWords("L:\norg 0x1FFFC\nbeq t0,t1,L\n", {0x11098000u}, "branch at the bottom of the range");
    expectError("org 0x8FFFFFF8\nj L\nnop\norg 0x90000000\nL:\n", "outside the current 256 MB region",
                "j across a 256 MB region");
    expectError("db 1\nnop\n", "misaligned address", "instruction after an odd db");
}

void testDelaySlots() {
    // The word after a transfer is its delay slot; the assembler never inserts or moves anything.
    expectWords("beq t0,t1,L\naddiu t0,t0,1\nL:\n", {0x11090001u, 0x25080001u}, "slot instruction kept in place");
    expectWords("jr ra\nmove v0,t0\n", {0x03E00008u, 0x01001025u}, "jr delay slot");
    expectError("jal f\njr ra\nf:\n", "'jr' in the delay slot of 'jal'", "jump in a jump's slot");
    expectError("bnez t0,L\nL: b L\n", "in the delay slot of 'bnez'", "a label doesn't end the slot");
    expectWords("eret\nb L\nnop\nL:\n", {0x42000018u, 0x10000001u, 0}, "eret has no delay slot");
}

void testRegisterNames() {
    expectWords("addu $zero,$at,$v0\naddu $8,$9,$10\naddu s8,fp,$31\n", {0x00220021u, 0x012A4021u, 0x03DFF021u},
                "register spellings");
    expectError("addu t0,t1,$09\n", "unknown register '$09'", "leading-zero register number");
    expectError("addu t0,t1,$f2\n", "unknown register '$f2'", "FP register name");
    expectError("x: nop\nx: nop\n", "label 'x' is defined twice", "duplicate label");
    expectError("K = 1\nK = 2\n", "symbol 'K' is defined twice", "duplicate equate");
    expectError("t0: nop\n", "is a register name", "register name as a label");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob t0\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob t0'", "error inside a mapped asm block");
    expectError("__asmline 7\naddiu t0,t1,70000\n__asmline 0\n", "line 7: asm { ... }: 'addiu' immediate 70000",
                "range error inside a mapped asm block");
    try {
        rcc::assembleMips("__asmline 7\nnop\n__asmline 0\nfrob t1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/mips.txt";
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
        std::cout << "mips_assembler_test: all checks passed (" << n << " manifest encodings, " << rejects
                  << " rejections)\n";
    } catch (const std::exception &e) {
        std::cerr << "mips_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
