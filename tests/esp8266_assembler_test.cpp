#include "codegen/esp8266/Esp8266Assembler.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::string word24(uint32_t w) {
    std::string s;
    s.push_back(static_cast<char>(w & 0xFF));
    s.push_back(static_cast<char>((w >> 8) & 0xFF));
    s.push_back(static_cast<char>((w >> 16) & 0xFF));
    return s;
}
std::string word16(uint32_t w) {
    std::string s;
    s.push_back(static_cast<char>(w & 0xFF));
    s.push_back(static_cast<char>((w >> 8) & 0xFF));
    return s;
}

// Builds a 24-bit RRR-family word from its six nibble fields, independently of
// Esp8266Assembler.cpp's own emitInsn24() call sites - see docs/platforms.md for where these
// field positions and every opcode constant below come from.
uint32_t rrr(uint32_t op0, uint32_t t, uint32_t s, uint32_t r, uint32_t op1, uint32_t op2) {
    return op0 | (t << 4) | (s << 8) | (r << 12) | (op1 << 16) | (op2 << 20);
}

void expectBytes(const std::string &asmText, const std::string &expected, const std::string &label) {
    std::string bytes = rcc::assembleEsp8266(asmText);
    require(bytes == expected, label + ": encoded bytes didn't match expectation");
}
void expectOne24(const std::string &asmLine, uint32_t expectedWord, const std::string &label) {
    expectBytes(asmLine + "\n", word24(expectedWord), label);
}
void expectOne16(const std::string &asmLine, uint32_t expectedWord, const std::string &label) {
    expectBytes(asmLine + "\n", word16(expectedWord), label);
}

// Every branch's displacement is relative to its own PC+4 (confirmed from the lx106 opcode
// tables - see docs/platforms.md), regardless of whether the branch itself is 2 or 3 bytes wide.
// A branch immediately followed by its own target label ("op L\nL:") therefore encodes
// delta = (instruction size) - 4: -1 for every 3-byte (24-bit) branch below.
constexpr int32_t kFallThroughDelta24 = -1;

// --- 3-register ALU (ar,as,at) --------------------------------------------
void testReg3Alu() {
    expectOne24("add a3,a4,a5", rrr(0, 5, 4, 3, 0, 8), "add");
    expectOne24("addx2 a3,a4,a5", rrr(0, 5, 4, 3, 0, 9), "addx2");
    expectOne24("addx4 a3,a4,a5", rrr(0, 5, 4, 3, 0, 10), "addx4");
    expectOne24("addx8 a3,a4,a5", rrr(0, 5, 4, 3, 0, 11), "addx8");
    expectOne24("sub a3,a4,a5", rrr(0, 5, 4, 3, 0, 12), "sub");
    expectOne24("subx2 a3,a4,a5", rrr(0, 5, 4, 3, 0, 13), "subx2");
    expectOne24("subx4 a3,a4,a5", rrr(0, 5, 4, 3, 0, 14), "subx4");
    expectOne24("subx8 a3,a4,a5", rrr(0, 5, 4, 3, 0, 15), "subx8");
    expectOne24("and a3,a4,a5", rrr(0, 5, 4, 3, 0, 1), "and");
    expectOne24("or a3,a4,a5", rrr(0, 5, 4, 3, 0, 2), "or");
    expectOne24("xor a3,a4,a5", rrr(0, 5, 4, 3, 0, 3), "xor");
    expectOne24("src a3,a4,a5", rrr(0, 5, 4, 3, 1, 8), "src");
    expectOne24("mull a3,a4,a5", rrr(0, 5, 4, 3, 2, 8), "mull");
    expectOne24("mul16u a3,a4,a5", rrr(0, 5, 4, 3, 1, 12), "mul16u");
    expectOne24("mul16s a3,a4,a5", rrr(0, 5, 4, 3, 1, 13), "mul16s");
    expectOne24("moveqz a3,a4,a5", rrr(0, 5, 4, 3, 3, 8), "moveqz");
    expectOne24("movnez a3,a4,a5", rrr(0, 5, 4, 3, 3, 9), "movnez");
    expectOne24("movltz a3,a4,a5", rrr(0, 5, 4, 3, 3, 10), "movltz");
    expectOne24("movgez a3,a4,a5", rrr(0, 5, 4, 3, 3, 11), "movgez");
    expectOne24("mov a3,a4", rrr(0, 4, 4, 3, 0, 2), "mov (pseudo, or rd,rs,rs)");
}

// --- 2-register forms -------------------------------------------------------
void testReg2() {
    expectOne24("neg a3,a4", rrr(0, 4, 0, 3, 0, 6), "neg");
    expectOne24("abs a3,a4", rrr(0, 4, 1, 3, 0, 6), "abs");
    expectOne24("srl a3,a4", rrr(0, 4, 0, 3, 1, 9), "srl");
    expectOne24("sra a3,a4", rrr(0, 4, 0, 3, 1, 11), "sra");
    expectOne24("sll a3,a4", rrr(0, 0, 4, 3, 1, 10), "sll");
    expectOne24("nsa a3,a4", rrr(0, 3, 4, 14, 0, 4), "nsa");
    expectOne24("nsau a3,a4", rrr(0, 3, 4, 15, 0, 4), "nsau");
}

// --- 1-register "as" forms, SSAI/SLLI/SRAI/SRLI/EXTUI shift-immediates -----
void testShiftsAndSar() {
    expectOne24("ssr a4", rrr(0, 0, 4, 0, 0, 4), "ssr");
    expectOne24("ssl a4", rrr(0, 0, 4, 1, 0, 4), "ssl");
    expectOne24("ssa8l a4", rrr(0, 0, 4, 2, 0, 4), "ssa8l");
    expectOne24("ssa8b a4", rrr(0, 0, 4, 3, 0, 4), "ssa8b");
    expectOne24("ssai 0", rrr(0, 0, 0, 4, 0, 4), "ssai 0");
    expectOne24("ssai 17", rrr(0, 1, 1, 4, 0, 4), "ssai 17 (s=1,t=1)");

    // slli ar,as,sa: sal=(32-sa)&0x1F packed as t=sal&0xF, op2 bit0 = sal>>4.
    expectOne24("slli a3,a4,1", rrr(0, 31 & 0xF, 4, 3, 1, (31 >> 4) & 1), "slli sa=1 (sal=31)");
    expectOne24("slli a3,a4,16", rrr(0, 16 & 0xF, 4, 3, 1, (16 >> 4) & 1), "slli sa=16 (sal=16)");
    expectOne24("srai a3,a4,0", rrr(0, 4, 0, 3, 1, 2), "srai sa=0");
    expectOne24("srai a3,a4,31", rrr(0, 4, 31 & 0xF, 3, 1, 2 | ((31 >> 4) & 1)), "srai sa=31");
    expectOne24("srli a3,a4,0", rrr(0, 4, 0, 3, 1, 4), "srli sa=0");
    expectOne24("srli a3,a4,15", rrr(0, 4, 15, 3, 1, 4), "srli sa=15");

    expectOne24("extui a3,a4,0,1", rrr(0, 4, 0, 3, 4, 0), "extui shift=0 bits=1");
    expectOne24("extui a3,a4,16,16", rrr(0, 4, 0, 3, 5, 15), "extui shift=16 bits=16");
}

// --- immediate ALU: addi/addmi/movi -----------------------------------------
void testImmArith() {
    expectOne24("addi a3,a4,-1", rrr(2, 3, 4, 12, 0, 0) | (0xFFu << 16), "addi -1");
    expectOne24("addi a3,a4,127", rrr(2, 3, 4, 12, 0, 0) | (127u << 16), "addi max");
    expectOne24("addi a3,a4,-128", rrr(2, 3, 4, 12, 0, 0) | (0x80u << 16), "addi min");
    expectOne24("addmi a3,a4,256", rrr(2, 3, 4, 13, 0, 0) | (1u << 16), "addmi 256");
    expectOne24("movi a3,0", rrr(2, 3, 0, 10, 0, 0), "movi 0");
    expectOne24("movi a3,2047", rrr(2, 3, (0x7FF >> 8) & 0xF, 10, 0, 0) | (0xFFu << 16), "movi 2047");
    expectOne24("movi a3,-2048", rrr(2, 3, (0x800 >> 8) & 0xF, 10, 0, 0) | ((0x800u & 0xFFu) << 16), "movi -2048");
}

void testOutOfRangeImmediateRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("addi a3,a4,128\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "addi with 128 (one past signed 8-bit max) should be rejected");
}

// --- loads/stores ------------------------------------------------------------
void testLoadsStores() {
    expectOne24("l8ui a3,a4,5", rrr(2, 3, 4, 0, 0, 0) | (5u << 16), "l8ui");
    expectOne24("s8i a3,a4,5", rrr(2, 3, 4, 4, 0, 0) | (5u << 16), "s8i");
    expectOne24("l16ui a3,a4,4", rrr(2, 3, 4, 1, 0, 0) | ((4u >> 1) << 16), "l16ui");
    expectOne24("l16si a3,a4,4", rrr(2, 3, 4, 9, 0, 0) | ((4u >> 1) << 16), "l16si");
    expectOne24("s16i a3,a4,4", rrr(2, 3, 4, 5, 0, 0) | ((4u >> 1) << 16), "s16i");
    expectOne24("l32i a3,a4,4", rrr(2, 3, 4, 2, 0, 0) | ((4u >> 2) << 16), "l32i");
    expectOne24("s32i a3,a4,4", rrr(2, 3, 4, 6, 0, 0) | ((4u >> 2) << 16), "s32i");
    expectOne24("l32i a3,a4", rrr(2, 3, 4, 2, 0, 0), "l32i (implicit 0 displacement)");
}

void testMisalignedDisplacementRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("l32i a3,a4,1\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "l32i with a non-4-aligned displacement should be rejected");
}

// --- register-compare / bit-test branches ------------------------------------
void testBranchesReg() {
    // beq@0 (3B), nop@3 (3B), L@6: delta = 6-(0+4) = 2.
    expectBytes("beq a3,a4,L\nnop\nL:\n", word24(rrr(7, 4, 3, 1, 0, 0) | (2u << 16)) + word24(0x0020f0u),
                "beq +2 (forward, over one 'nop')");
    // L@0, nop@0 (3B, ends 3), bne@3: delta = 0-(3+4) = -7.
    expectBytes("L:\nnop\nbne a3,a4,L\n",
                word24(0x0020f0u) + word24(rrr(7, 4, 3, 9, 0, 0) | ((static_cast<uint32_t>(-7) & 0xFFu) << 16)),
                "bne -7 (backward)");
    uint32_t d = static_cast<uint32_t>(kFallThroughDelta24) & 0xFFu;
    expectOne24("blt a3,a4,L\nL:", rrr(7, 4, 3, 2, 0, 0) | (d << 16), "blt (fall-through)");
    expectOne24("bltu a3,a4,L\nL:", rrr(7, 4, 3, 3, 0, 0) | (d << 16), "bltu");
    expectOne24("bge a3,a4,L\nL:", rrr(7, 4, 3, 10, 0, 0) | (d << 16), "bge");
    expectOne24("bgeu a3,a4,L\nL:", rrr(7, 4, 3, 11, 0, 0) | (d << 16), "bgeu");
    expectOne24("bnone a3,a4,L\nL:", rrr(7, 4, 3, 0, 0, 0) | (d << 16), "bnone");
    expectOne24("bany a3,a4,L\nL:", rrr(7, 4, 3, 8, 0, 0) | (d << 16), "bany");
    expectOne24("ball a3,a4,L\nL:", rrr(7, 4, 3, 4, 0, 0) | (d << 16), "ball");
    expectOne24("bnall a3,a4,L\nL:", rrr(7, 4, 3, 12, 0, 0) | (d << 16), "bnall");
    expectOne24("bbc a3,a4,L\nL:", rrr(7, 4, 3, 5, 0, 0) | (d << 16), "bbc");
    expectOne24("bbs a3,a4,L\nL:", rrr(7, 4, 3, 13, 0, 0) | (d << 16), "bbs");
}

void testBranchRangeRejected() {
    bool threw = false;
    try {
        std::string asmText = "blt a3,a4,L\n";
        for (int i = 0; i < 100; i++) asmText += "nop\n";
        asmText += "L:\n";
        rcc::assembleEsp8266(asmText);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a register-compare branch target far past the signed 8-bit range should be rejected");
}

void testBitTestBranches() {
    uint32_t d = static_cast<uint32_t>(kFallThroughDelta24) & 0xFFu;
    expectOne24("bbci a3,0,L\nL:", rrr(7, 0, 3, 6, 0, 0) | (d << 16), "bbci bit=0");
    expectOne24("bbci a3,17,L\nL:", (rrr(7, 1, 3, 6, 0, 0) | (1u << 12)) | (d << 16), "bbci bit=17");
    expectOne24("bbsi a3,0,L\nL:", rrr(7, 0, 3, 14, 0, 0) | (d << 16), "bbsi bit=0");
}

void testZeroCompareBranches() {
    uint32_t d12 = static_cast<uint32_t>(kFallThroughDelta24) & 0xFFFu;
    expectOne24("beqz a3,L\nL:", rrr(6, 1, 3, 0, 0, 0) | (d12 << 12), "beqz");
    expectOne24("bnez a3,L\nL:", rrr(6, 0, 3, 0, 0, 0) | 0x50u | (d12 << 12), "bnez");
    expectOne24("bltz a3,L\nL:", rrr(6, 0, 3, 0, 0, 0) | 0x90u | (d12 << 12), "bltz");
    expectOne24("bgez a3,L\nL:", rrr(6, 0, 3, 0, 0, 0) | 0xd0u | (d12 << 12), "bgez");
}

void testImmediateCompareBranches() {
    uint32_t d = static_cast<uint32_t>(kFallThroughDelta24) & 0xFFu;
    // beqi a3,1,L: b4const index of 1 is 1.
    expectOne24("beqi a3,1,L\nL:", rrr(6, 0x2, 3, 1, 0, 0) | (d << 16), "beqi imm=1");
    expectOne24("bnei a3,-1,L\nL:", rrr(6, 0x6, 3, 0, 0, 0) | (d << 16), "bnei imm=-1 (idx 0)");
    expectOne24("blti a3,256,L\nL:", rrr(6, 0xa, 3, 15, 0, 0) | (d << 16), "blti imm=256 (idx 15)");
    expectOne24("bgeui a3,32768,L\nL:", rrr(6, 0xf, 3, 0, 0, 0) | (d << 16), "bgeui imm=32768 (idx 0)");

    bool threw = false;
    try {
        rcc::assembleEsp8266("beqi a3,9,L\nL:\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "beqi with a value not in the b4const table should be rejected");
}

// --- jumps/calls ---------------------------------------------------------------
void testJumpsAndCalls() {
    // j@0 (3B), nop@3 (3B), L@6: delta = 6-4 = 2.
    expectBytes("j L\nnop\nL:\n",
                word24(((static_cast<uint32_t>(2) & 0x3FFFFu) << 6) | 0x6u) + word24(0x0020f0u),
                "j +2 (forward over one nop)");
    // call0@0 (3B, ends 3), db 0 pads to 4, L@4: pcAligned=0, delta=4-4=0, word4=0.
    expectBytes("call0 L\ndb 0\nL:\n", word24(((0u) << 6) | 0x5u) + std::string(1, '\0'),
                "call0 (4-aligned fall-through, padded)");
    expectOne24("callx0 a4", rrr(0, 0xc, 4, 0, 0, 0), "callx0");
    expectOne24("jx a4", rrr(0, 0xa, 4, 0, 0, 0), "jx");
    expectOne24("ret", 0x000080u, "ret");
}

void testCall0MisalignedRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("nop.n\ncall0 L\nL:\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "'call0' whose target isn't 4-byte aligned relative to its own aligned PC should be rejected");
}

// --- l32r: backward-only literal pool -----------------------------------------
void testL32rBackwardOffset() {
    // "LIT: dw 42" at address 0 (4 bytes), "l32r a2,LIT" at address 4: pc=4,
    // (pc+3)&~3 = 4, delta = 0-4 = -4, imm16 = (-4>>2)&0xFFFF = 0xFFFF.
    std::string bytes = rcc::assembleEsp8266("LIT: dw 42\nl32r a2,LIT\n");
    require(bytes.size() == 7, "dw (4 bytes) + l32r (3 bytes) should total 7 bytes");
    uint32_t insn = static_cast<uint8_t>(bytes[4]) | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[5])) << 8) |
                    (static_cast<uint32_t>(static_cast<uint8_t>(bytes[6])) << 16);
    uint32_t expected = 0x000001u | (2u << 4) | (0xFFFFu << 8);
    require(insn == expected, "l32r -4 (literal immediately before, 4-aligned)");
}

void testL32rForwardRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("l32r a2,LIT\nLIT: dw 42\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "'l32r' can only reference a literal before it, never after");
}

// --- special registers --------------------------------------------------------
void testSpecialRegisters() {
    expectOne24("rsr a2,sar", rrr(0, 2, 3, 0, 3, 0), "rsr a2,sar");
    expectOne24("wsr a2,ps", rrr(0, 2, 0xE6 & 0xF, (0xE6 >> 4) & 0xF, 3, 1), "wsr a2,ps (sr=230=0xE6)");
    expectOne24("xsr a2,ccount", rrr(0, 2, 0xEA & 0xF, (0xEA >> 4) & 0xF, 1, 6), "xsr a2,ccount (sr=234=0xEA)");
    expectOne24("rsr a2,5", rrr(0, 2, 5, 0, 3, 0), "rsr a2,5 (bare number)");
}

// --- sync/system group ---------------------------------------------------------
void testSystemGroup() {
    expectOne24("isync", 0x002000u, "isync");
    expectOne24("rsync", 0x002010u, "rsync");
    expectOne24("esync", 0x002020u, "esync");
    expectOne24("dsync", 0x002030u, "dsync");
    expectOne24("excw", 0x002080u, "excw");
    expectOne24("memw", 0x0020c0u, "memw");
    expectOne24("extw", 0x0020d0u, "extw");
    expectOne24("nop", 0x0020f0u, "nop");
    expectOne24("ill", 0x000000u, "ill");
    expectOne24("syscall", 0x005000u, "syscall");
    expectOne24("simcall", 0x005100u, "simcall");
    expectOne24("rfe", 0x003000u, "rfe");
    expectOne24("rfde", 0x003200u, "rfde");
    expectOne24("break 1,2", 0x004000u | (1u << 8) | (2u << 4), "break");
    expectOne24("rfi 2", 0x003010u | (2u << 8), "rfi");
    expectOne24("rsil a3,5", 0x006000u | (5u << 8) | (3u << 4), "rsil");
    expectOne24("waiti 3", 0x007000u | (3u << 8), "waiti");
}

// --- 16-bit density instructions ------------------------------------------------
void testNarrowInstructions() {
    expectOne16("l32i.n a2,a3,4", 0x0008u | (2u << 4) | (3u << 8) | (1u << 12), "l32i.n");
    expectOne16("s32i.n a2,a3,4", 0x0009u | (2u << 4) | (3u << 8) | (1u << 12), "s32i.n");
    expectOne16("add.n a3,a4,a5", 0x000au | (3u << 12) | (4u << 8) | (5u << 4), "add.n");
    expectOne16("addi.n a3,a4,-1", 0x000bu | (3u << 12) | (4u << 8) | (0u << 4), "addi.n -1");
    expectOne16("addi.n a3,a4,15", 0x000bu | (3u << 12) | (4u << 8) | (15u << 4), "addi.n 15");
    expectOne16("mov.n a3,a4", 0x000du | (4u << 8) | (3u << 4), "mov.n");
    expectOne16("movi.n a3,-32", 0x000cu | (3u << 8) | (6u << 4) | (0u << 12), "movi.n -32");
    expectOne16("movi.n a3,95", 0x000cu | (3u << 8) | (5u << 4) | (15u << 12), "movi.n 95");
    expectOne16("ret.n", 0xf00du, "ret.n");
    expectOne16("nop.n", 0xf03du, "nop.n");
    expectOne16("ill.n", 0xf06du, "ill.n");
    expectOne16("break.n 5", 0xf02du | (5u << 8), "break.n");
    // beqz.n@0 (2B), L@2 (immediately after): delta = 2-(0+4) = -2 -> out of the uimm6 [0,63]
    // forward-only range, so the fall-through case instead needs a one-instruction gap to land
    // on a representable (>=0) forward delta: beqz.n@0 (2B), nop.n@2 (2B), L@4: delta=4-4=0.
    expectBytes("beqz.n a3,L\nnop.n\nL:\n",
                word16(0x008cu | (3u << 8) | (8u << 4) | (0u << 12)) + word16(0xf03du), "beqz.n +0");
    expectBytes("bnez.n a3,L\nnop.n\nL:\n",
                word16(0x00ccu | (3u << 8) | (0xcu << 4) | (0u << 12)) + word16(0xf03du), "bnez.n +0");
}

void testNarrowBackwardBranchRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("L:\nnop.n\nbeqz.n a3,L\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "'beqz.n' can only branch forward");
}

// --- every register, a0-a15, by bare number and by role alias ------------------
void testRegisterNames() {
    for (int i = 0; i <= 15; i++) {
        std::string bytes = rcc::assembleEsp8266("mov.n a0,a" + std::to_string(i) + "\n");
        uint32_t expected = 0x000du | (static_cast<uint32_t>(i) << 8);
        require(bytes == word16(expected), "bare register name a" + std::to_string(i));
    }
    static const std::pair<const char *, int> kAliases[] = {
        {"ra", 0}, {"sp", 1}, {"t0", 2}, {"t1", 3}, {"t2", 4}, {"fp", 5}, {"s1", 6}, {"t3", 7}, {"t4", 8}, {"t5", 9}, {"t6", 10},
    };
    for (const auto &[name, num] : kAliases) {
        std::string bytes = rcc::assembleEsp8266(std::string("mov.n a0,") + name + "\n");
        uint32_t expected = 0x000du | (static_cast<uint32_t>(num) << 8);
        require(bytes == word16(expected), std::string("role alias '") + name + "'");
    }
}

// --- directives: org/ramorg/ram/db/dh/dw ----------------------------------------
void testDataDirectivesAndOrg() {
    std::string bytes = rcc::assembleEsp8266("org 0x40100000\nL: dw 0x12345678\n");
    require(bytes.size() == 4 && static_cast<uint8_t>(bytes[0]) == 0x78 && static_cast<uint8_t>(bytes[3]) == 0x12,
            "'dw' little-endian");
    bytes = rcc::assembleEsp8266("db 1,2,3\n");
    require(bytes.size() == 3 && bytes[0] == 1 && bytes[1] == 2 && bytes[2] == 3, "'db' byte sequence");
    bytes = rcc::assembleEsp8266("dh 0x1234\n");
    require(bytes.size() == 2 && static_cast<uint8_t>(bytes[0]) == 0x34 && static_cast<uint8_t>(bytes[1]) == 0x12,
            "'dh' little-endian");
}

void testRamDirectivesProduceNoBytes() {
    std::string bytes = rcc::assembleEsp8266("nop\nramorg 0x3FFE8000\nL: ram 4\n");
    require(bytes.size() == 3, "'ramorg'/'ram' should emit no IRAM bytes at all (only the 'nop' before it does)");
}

void testInstructionAfterRamOrgRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("ramorg 0x3FFE8000\nnop\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "an instruction after 'ramorg' should be rejected");
}

void testRamOutsideRamorgRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("ram 4\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "'ram' outside 'ramorg' should be rejected");
}

// --- object-mode: external symbols become relocations --------------------------
void testObjectModeCall0BecomesRelocation() {
    rcc::ObjectFile obj = rcc::assembleEsp8266Object("call0 fn_other\n");
    bool found = false;
    for (const auto &reloc : obj.relocations) {
        if (reloc.symbolName == "fn_other") {
            require(reloc.type == rcc::kEsp8266RelocCall0, "a cross-object 'call0' should use the Call0 relocation kind");
            found = true;
        }
    }
    require(found, "'call0 fn_other' with fn_other undefined in this object should defer as a relocation");
}

void testObjectModeRamAndFlashDwRelocations() {
    rcc::ObjectFile obj = rcc::assembleEsp8266Object("org 0\nL: dw g_other\n dw fn_other\n");
    bool foundRam = false, foundFlash = false;
    for (const auto &reloc : obj.relocations) {
        if (reloc.symbolName == "g_other" && reloc.type == rcc::kEsp8266RelocAbs32Ram) foundRam = true;
        if (reloc.symbolName == "fn_other" && reloc.type == rcc::kEsp8266RelocAbs32Flash) foundFlash = true;
    }
    require(foundRam, "'dw g_other' should relocate as RAM-space (g_ prefix)");
    require(foundFlash, "'dw fn_other' should relocate as flash-space (fn_ prefix)");
}

void testObjectModeLocalRamAddressGetsBaseShift() {
    rcc::ObjectFile obj = rcc::assembleEsp8266Object("org 0\nramorg 0\ng_x: ram 4\norg 0\ndw g_x\n");
    bool found = false;
    for (const auto &reloc : obj.relocations) {
        if (reloc.symbolName == "..d" && reloc.type == rcc::kEsp8266RelocAbs32Ram) found = true;
    }
    require(found, "a local RAM-space label used in 'dw' should relocate against '..d'");
}

void testPlainModeUndefinedSymbolThrows() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("call0 fn_other\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "assembleEsp8266 should reject an undefined symbol, unlike assembleEsp8266Object");
}

void testBracketedOperandRejected() {
    bool threw = false;
    try {
        rcc::assembleEsp8266("l32i a2,[a3]\n");
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a bracketed memory operand isn't part of this dialect and should be rejected");
}

}  // namespace

int main() {
    try {
        testReg3Alu();
        testReg2();
        testShiftsAndSar();
        testImmArith();
        testOutOfRangeImmediateRejected();
        testLoadsStores();
        testMisalignedDisplacementRejected();
        testBranchesReg();
        testBranchRangeRejected();
        testBitTestBranches();
        testZeroCompareBranches();
        testImmediateCompareBranches();
        testJumpsAndCalls();
        testCall0MisalignedRejected();
        testL32rBackwardOffset();
        testL32rForwardRejected();
        testSpecialRegisters();
        testSystemGroup();
        testNarrowInstructions();
        testNarrowBackwardBranchRejected();
        testRegisterNames();
        testDataDirectivesAndOrg();
        testRamDirectivesProduceNoBytes();
        testInstructionAfterRamOrgRejected();
        testRamOutsideRamorgRejected();
        testObjectModeCall0BecomesRelocation();
        testObjectModeRamAndFlashDwRelocations();
        testObjectModeLocalRamAddressGetsBaseShift();
        testPlainModeUndefinedSymbolThrows();
        testBracketedOperandRejected();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
