#include "codegen/arm/ArmAssembler.h"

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
    std::string got = rcc::assembleArm(asmText);
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleArm(asmText);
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

// Every entry of tests/isa/arm.txt: `mnemonic | form | extension | UAL | example... | words`,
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
    require(rejected > 20, "manifest had only " + std::to_string(rejected) + " reserved entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue, frame access and call sequence ArmCodegen.cpp emits.
    expectWords("sub sp,sp,4\nstind sp,fp\nsub sp,sp,4\nstind sp,lr\nmov fp,sp\n",
                {0xE24DD004u, 0xE58DB000u, 0xE24DD004u, 0xE58DE000u, 0xE1A0B00Du}, "prologue");
    expectWords("movw r2,0x5678\nmovt r2,0x1234\nldind r2,r0\nmul r0,r0,r1\nlsl r0,r0,r1\n",
                {0xE3052678u, 0xE3412234u, 0xE5920000u, 0xE0000190u, 0xE1A00110u}, "global load and arithmetic");
    expectWords("cmp r0,r1\nmov r0,0\nmovlt r0,1\nblx r3\nbx lr\n",
                {0xE1500001u, 0xE3A00000u, 0xB3A00001u, 0xE12FFF33u, 0xE12FFF1Eu}, "compare and call");
}

void testMulOperandFields() {
    // MUL Rd, Rn, Rm keeps Rn in bits 3:0 and Rm in bits 11:8; UMULL likewise.
    expectWords("mul r0,r1,r2\n", {0xE0000291u}, "mul field order");
    expectWords("umull r0,r1,r2,r3\n", {0xE0810392u}, "umull field order");
}

void testLabelOperands() {
    expectWords("org 0x12340000\nmovw r0,x\nmovt r0,x\nx:\n", {0xE3000008u, 0xE3410234u}, "movw/movt label halves");
    expectWords("k = 0x55\nmov r0,k\nmovw r1,k\n", {0xE3A00055u, 0xE3001055u}, "equate as immediate");
    expectWords("ldr r0,[r1+k]\nk = 8\n", {0xE5910008u}, "forward equate as offset");
    expectWords("adr r0,L\nL:\n", {0xE24F0004u}, "adr to the next instruction");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleArmObject("movw r0,ext\nmovt r0,ext\nbl fn\nblx fn\nb local\nlocal:\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kArmRelocMovWLo && obj.relocations[0].offset == 0, "movw relocation");
    require(obj.relocations[1].type == rcc::kArmRelocMovTHi && obj.relocations[1].offset == 4, "movt relocation");
    require(obj.relocations[2].type == rcc::kArmRelocRel24 && obj.relocations[2].offset == 8, "bl relocation");
    require(obj.relocations[3].type == rcc::kArmRelocRel24 && obj.relocations[3].offset == 12, "blx relocation");
    require(static_cast<uint8_t>(obj.textBytes[15]) == 0xFA, "blx label keeps its unconditional opcode");
    bool threw = false;
    try {
        rcc::assembleArmObject("ldr r0,ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("PC-relative reference to external symbol 'ext'") != std::string::npos;
    }
    require(threw, "a PC-relative load from an external symbol must be rejected");
    threw = false;
    try {
        rcc::assembleArmObject("mov r0,here\nhere:\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("needs a relocation") != std::string::npos;
    }
    require(threw, "an address in a data-processing immediate must be rejected in object mode");
}

void testBranchRange() {
    expectWords("L: b L\n", {0xEAFFFFFEu}, "self branch");
    // `org` moves the base without resetting the offset, so L lands at org + 4.
    expectWords("b L\norg 0x2000000\nL:\n", {0xEA7FFFFFu}, "branch at the top of the 24-bit range");
    expectError("b L\norg 0x2000004\nL:\n", "out of 24-bit range", "branch past the 24-bit range");
    expectWords("L: nop\norg 0x1FFFFF4\nb L\n", {0xE320F000u, 0xEA800000u}, "branch at the bottom of the 24-bit range");
    expectError("b L\ndb 0\nL:\n", "isn't word-aligned", "unaligned branch target");
    expectError("ldr r0,L\norg 0x2000\nL:\n", "out of range -4095..4095", "literal load out of range");
    expectError("adr r0,L\norg 0x1001\nL:\n", "can't be encoded", "adr offset with no rotated form");
}

void testRejections() {
    expectError("frob r0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("addiu r0,r1,4\n", "invalid suffix 'iu' on 'add'", "MIPS mnemonic");
    expectError("cbz r0,L\nL:\n", "unknown instruction 'cbz'", "Thumb-only instruction");
    expectError("addzz r0,r1,r2\n", "invalid suffix 'zz' on 'add'", "bad condition suffix");
    expectError("cmps r0,r1\n", "invalid suffix 's' on 'cmp'", "compare takes no S suffix");
    expectError("umaals r0,r1,r2,r3\n", "invalid suffix 's' on 'umaal'", "umaal takes no S suffix");
    expectError("dmbeq\n", "'dmb' can't take a condition code", "unconditional barrier");
    expectError("add r0,r1\nadd r0\n", "takes 'rd, rn, operand2' or 'rd, operand2'", "too few operands");
    expectError("mul r0,r1,r2,r3\n", "takes '{rd,} rn, rm'", "too many operands");
    expectError("add r16,r1,r2\n", "must be a core register (r0-r15), not 'r16'", "bad register name");
    expectError("mul r0,r1,5\n", "must be a core register", "immediate where a register is needed");
    expectError("add r0,r1,0x101\n", "0x101 can't be encoded as a rotated 8-bit constant", "unencodable constant");
    expectError("mov r0,0x10001\n", "can't be encoded", "mov constant too wide for MOVW");
    expectError("movw r0,0x10000\n", "out of range 0..0xffff", "movw immediate");
    expectError("add r0,r1,r2,lsl 32\n", "out of range 0..31", "lsl amount");
    expectError("add r0,r1,r2,ror 0\n", "out of range 1..31", "ror #0");
    expectError("add r0,r1,5,lsl 2\n", "can't be shifted", "shifted immediate");
    expectError("add r0,r1,r2,r3\n", "takes 'rd, rn, operand2'", "fourth operand not a shift");
    expectError("mov r0,r1,r2\n", "must be a shift", "third mov operand not a shift");
    expectError("ldr r0,r1\n", "must be an address", "register as address");
    expectError("ldr r0,[r1 4]\n", "expected '+' or '-' after the base register", "missing offset sign");
    expectError("ldr r0,[4]\n", "must start with a base register", "address without base");
    expectError("ldr r0,[r1+4],4\n", "can't also have an offset", "pre and post offset");
    expectError("ldr r0,xb [r1]\n", "unknown address prefix 'xb'", "bad address prefix");
    expectError("ldrh r0,[r1+r2 lsl 1]\n", "has no scaled-register offset", "scaled halfword offset");
    expectError("str r0,L\nL:\n", "has no PC-relative label form", "store to a label");
    expectError("ldrd r0,r2,[r3]\n", "second register must be r1", "ldrd pair");
    expectError("ldrexd r1,r2,[r3]\n", "needs an even first register", "ldrexd odd");
    expectError("ldrex r0,[r1+4]\n", "'[rn]' with no offset", "ldrex offset");
    expectError("ldm r0\n", "needs at least one register", "empty list");
    expectError("ldm r0,r5-r2\n", "runs backwards", "backward range");
    expectError("ldm r0,5\n", "a register or register range", "number in list");
    expectError("ldm wb r0,r1,user\n", "can't write back", "user registers with writeback");
    expectError("blxeq L\nL:\n", "'blx label' can't take a condition code", "conditional blx label");
    expectError("b r0\n", "must be a label", "branch to register");
    expectError("b nowhere\n", "undefined symbol 'nowhere'", "undefined label");
    expectError("msr cpsr_q,r0\n", "status register with fields", "bad msr field");
    expectError("msr cpsr_ff,r0\n", "status register with fields", "duplicate msr field");
    expectError("mrs r0,foo\n", "apsr, cpsr, spsr or a banked register", "bad mrs source");
    expectError("mcr p16,0,r0,c0,c0,0\n", "a coprocessor (p0-p15)", "coprocessor 16");
    expectError("mcr p15,0,r0,c16,c0,0\n", "a coprocessor register (c0-c15)", "coprocessor register 16");
    expectError("mcr p15,8,r0,c0,c0,0\n", "out of range 0..7", "mcr opc1");
    expectError("cdp p1,0,c0,c0,c0\n", "takes 'coproc, opc1, crd, crn, crm, opc2'", "cdp without opc2");
    expectError("mrc p11,0,r0,c0,c0,0\n", "VFP/Advanced SIMD", "VFP coprocessor");
    expectError("ldc p1,c2,[r3],option 256\n", "out of range 0..255", "ldc option");
    expectError("ldc p1,c2,[r3+r4]\n", "no register-offset form", "ldc register offset");
    expectError("dmb foo\n", "'foo' isn't a valid 'dmb' option", "bad barrier option");
    expectError("cpsie x\n", "interrupt flags", "bad cps flags");
    expectError("setend xe\n", "'be' or 'le'", "bad setend");
    expectError("srsdb r0,19\n", "'sp' or 'wb sp'", "srs base not sp");
    expectError("sxtb r0,r1,lsl 8\n", "'ror 8', 'ror 16' or 'ror 24'", "extend with lsl");
    expectError("ssat r0,8,r1,ror 2\n", "'lsl n' or 'asr n'", "ssat with ror");
    expectError("pkhbt r0,r1,r2,asr 2\n", "'lsl n'", "pkhbt with asr");
    expectError("bfc r0,8,25\n", "out of range 1..24", "bfc too wide");
    expectError("smc 16\n", "out of range 0..15", "smc imm4");
    expectError("bkpt 0x10000\n", "out of range 0..65535", "bkpt imm16");
    expectError("dbg 16\n", "out of range 0..15", "dbg option");
    expectError("ldr r0,[r1+0x100000000]\n", "doesn't fit in 32 bits", "number too large");
    expectError("add r0,r1,[r2]\n", "must be an immediate", "bracketed operand2");
    expectError("times (2) nop\n", "'times' isn't part of this target's dialect", "times");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob r0\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob r0'", "error inside a mapped asm block");
    expectError("__asmline 7\n\nldr r0,[r1,4]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    try {
        rcc::assembleArm("__asmline 7\nnop\n__asmline 0\nfrob r1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/arm.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testMulOperandFields();
        testLabelOperands();
        testObjectRelocations();
        testBranchRange();
        testRejections();
        testAsmLineMapping();
        std::cout << "arm_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " reserved encodings rejected)\n";
    } catch (const std::exception &e) {
        std::cerr << "arm_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
