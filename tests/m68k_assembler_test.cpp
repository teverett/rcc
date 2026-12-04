#include "codegen/m68k/M68kAssembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::string bytes(const std::vector<uint8_t> &bs) { return std::string(bs.begin(), bs.end()); }

std::string hex(const std::string &bs) {
    std::ostringstream o;
    size_t n = 0;
    for (char c : bs) {
        if (n++ == 24) {
            o << "... ";
            break;
        }
        o << std::hex << "0x" << static_cast<unsigned>(static_cast<uint8_t>(c)) << " ";
    }
    return o.str();
}

std::vector<std::string> failures;

void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
}

void expectBytes(const std::string &asmText, const std::vector<uint8_t> &bs, const std::string &label) {
    std::string got = rcc::assembleM68k(asmText);
    require(got == bytes(bs), label + ": got " + hex(got) + "expected " + hex(bytes(bs)));
}

void expectError(const std::function<void()> &assemble, const std::string &needle, const std::string &label) {
    try {
        assemble();
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    expectError([&] { rcc::assembleM68k(asmText); }, needle, label);
}

void expectBytesCpu(const std::string &asmText, rcc::M68kCpu cpu, const std::vector<uint8_t> &bs,
                     const std::string &label) {
    std::string got = rcc::assembleM68k(asmText, cpu);
    require(got == bytes(bs), label + ": got " + hex(got) + "expected " + hex(bytes(bs)));
}

void expectErrorCpu(const std::string &asmText, rcc::M68kCpu cpu, const std::string &needle,
                     const std::string &label) {
    expectError([&] { rcc::assembleM68k(asmText, cpu); }, needle, label);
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

// Opcode words produced by accepted 68000-instruction entries (first word of each).
std::vector<uint16_t> firstWords;

// Every entry of tests/isa/m68k.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where the
// example's own lines are separated by " | ", a byte may be written `0xNN*count`, and a rejected entry's last
// field is `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    std::map<std::string, int> extensions;
    std::set<std::string> mnemonics;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        std::string ext = trim(parts[2]);
        extensions[ext]++;
        std::string asmText;
        for (size_t i = 4; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        std::string label = "manifest '" + trim(raw) + "'";
        if (last == "REJECT" || last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        std::vector<uint8_t> bs;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) {
            size_t star = tok.find('*');
            uint8_t b = static_cast<uint8_t>(std::stoul(tok.substr(0, star), nullptr, 16));
            int n = star == std::string::npos ? 1 : std::stoi(tok.substr(star + 1));
            bs.insert(bs.end(), static_cast<size_t>(n), b);
        }
        collect([&] { expectBytes(asmText, bs, label); });
        if (ext == "68000") mnemonics.insert(trim(parts[0]));
        if (ext == "68000" && bs.size() >= 2 && asmText.find('\n') == asmText.size() - 1) {
            firstWords.push_back(static_cast<uint16_t>((bs[0] << 8) | bs[1]));
        }
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    for (const char *e : {"68000", "rcc", "reserved", "invalid", "out-of-scope"}) {
        require(extensions.count(e), std::string("manifest has no '") + e + "' entries");
    }
    // Every MC68000 mnemonic (condition-code families counted once per condition).
    for (const char *m : {"abcd", "add", "adda", "addi", "addq", "addx", "and", "andi", "asl", "asr", "bchg", "bclr",
                          "bset", "btst", "bra", "bsr", "beq", "bne", "bhi", "bls", "bcc", "bcs", "bvc", "bvs", "bpl",
                          "bmi", "bge", "blt", "bgt", "ble", "chk", "clr", "cmp", "cmpa", "cmpi", "cmpm", "dbt",
                          "dbf", "dbeq", "divs", "divu", "eor", "eori", "exg", "ext", "illegal", "jmp", "jsr", "lea",
                          "link", "lsl", "lsr", "move", "movea", "movem", "movep", "moveq", "muls", "mulu", "nbcd",
                          "neg", "negx", "nop", "not", "or", "ori", "pea", "reset", "rol", "ror", "roxl", "roxr",
                          "rte", "rtr", "rts", "sbcd", "st", "sf", "seq", "sne", "stop", "sub", "suba", "subi",
                          "subq", "subx", "swap", "tas", "trap", "trapv", "tst", "unlk"}) {
        require(mnemonics.count(m), std::string("manifest has no accepted entry for '") + m + "'");
    }
    require(checked > 1500, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 550, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// The 68000 reserves the line-1010 and line-1111 opcode words; no instruction may produce one, and
// 0x4AFC is the ILLEGAL instruction alone.
void testReservedOpcodeSpace() {
    require(firstWords.size() > 1000, "too few opcode words collected");
    int illegal = 0;
    for (uint16_t w : firstWords) {
        require((w >> 12) != 0xA && (w >> 12) != 0xF, "an instruction produced reserved line-A/line-F word " +
                                                           hex(std::string{static_cast<char>(w >> 8), static_cast<char>(w)}));
        if (w == 0x4AFC) illegal++;
    }
    require(illegal == 1, "0x4AFC produced by " + std::to_string(illegal) + " entries, expected only ILLEGAL");
}

void testCodegenSequences() {
    // M68kLinkerFactory.cpp's entry sequence and M68kCodegen.cpp's prologue/epilogue and frame accesses.
    expectBytes("org 0\n_start:\n    move.l #1048576,sp\n    jsr fn_main\nhalt:\n    bra halt\nfn_main:\n"
                "    link a6,#-8\n    move.l 8(a6),d0\n    move.l d0,-4(a6)\n    move.l d0,-(sp)\n"
                "    move.l (sp)+,d1\n    addq.l #4,sp\n    jsr (a0)\n    unlk a6\n    rts\n",
                {0x2E, 0x7C, 0x00, 0x10, 0x00, 0x00, 0x4E, 0xB9, 0x00, 0x00, 0x00, 0x10, 0x60, 0x00, 0xFF, 0xFE,
                 0x4E, 0x56, 0xFF, 0xF8, 0x20, 0x2E, 0x00, 0x08, 0x2D, 0x40, 0xFF, 0xFC, 0x2F, 0x00, 0x22, 0x1F,
                 0x58, 0x8F, 0x4E, 0x90, 0x4E, 0x5E, 0x4E, 0x75},
                "entry sequence and a function frame");
    // 32-bit multiply from three MULU.W partial products.
    expectBytes("move.l d0,d2\nswap d2\nmulu.w d1,d2\nmove.l d1,d3\nswap d3\nmulu.w d0,d3\nadd.w d3,d2\n"
                "swap d2\nclr.w d2\nmulu.w d1,d0\nadd.l d2,d0\n",
                {0x24, 0x00, 0x48, 0x42, 0xC4, 0xC1, 0x26, 0x01, 0x48, 0x43, 0xC6, 0xC0, 0xD4, 0x43, 0x48, 0x42,
                 0x42, 0x42, 0xC0, 0xC1, 0xD0, 0x82},
                "multiply sequence");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleM68kObject(
        "jsr ext\nlea local,a0\nlocal: move.l #local,d0\nmove.l #ext+8,d1\ndc.l local\nmove.l ext,(a0)\n");
    require(obj.relocations.size() == 6, "expected six relocations, got " + std::to_string(obj.relocations.size()));
    const uint32_t offsets[] = {2, 8, 14, 20, 24, 30};
    const char *names[] = {"ext", "..", "..", "ext", "..", "ext"};
    for (size_t i = 0; i < 6; i++) {
        require(obj.relocations[i].offset == offsets[i] && obj.relocations[i].symbolName == names[i],
                "relocation " + std::to_string(i) + " is at " + std::to_string(obj.relocations[i].offset) + " for " +
                    obj.relocations[i].symbolName);
        require(obj.relocations[i].type == rcc::kM68kRelocAbs32, "relocation kind");
    }
    require(static_cast<uint8_t>(obj.textBytes[23]) == 8, "ext+8 keeps its addend");
    require(static_cast<uint8_t>(obj.textBytes[17]) == 12, "a local label is its object offset");

    rcc::ObjectFile pic = rcc::assembleM68kObject("p1: nop\np2: lea p1(pc),a0\nbra p1\nbsr.s p2\nmoveq #p2-p1,d0\n");
    require(pic.relocations.empty(), "pc-relative references and label differences need no relocation");

    auto object = [](const std::string &text) { return [text] { rcc::assembleM68kObject(text); }; };
    expectError(object("bra ext\n"), "branch to external symbol 'ext'", "branch to an external");
    expectError(object("bsr ext\n"), "branch to external symbol 'ext'", "bsr to an external");
    expectError(object("lea ext(pc),a0\n"), "pc-relative reference to external symbol 'ext'", "pc-relative external");
    expectError(object("move.w ext.w,d0\n"), "can't refer to external symbol 'ext'", "absolute short external");
    expectError(object("L: move.w #L,d0\n"), "can't hold a relocatable address", "word immediate of a label");
    expectError(object("L: dc.w L\n"), "can't hold a relocatable address", "dc.w of a label");
    expectError(object("move.l 4(a0),ext(a1)\n"), "can't refer to external symbol 'ext'", "displacement of an external");
    expectError(object("L: move.l #L+L,d0\n"), "isn't a single address plus a constant", "a local address counted twice");
    expectError(object("move.l #0-ext,d0\n"), "can only be added to a constant", "subtracted external");
    expectError(object("move.l #e1+e2,d0\n"), "at most one external symbol", "two externals");
    expectError(object("bra 0x1234\n"), "target must be a label in this file", "branch to a constant");

    std::string raw = rcc::assembleM68k("org 0x1000\nbra 0x1000\n");
    require(raw == bytes({0x60, 0x00, 0xFF, 0xFE}), "raw mode branches to an absolute address");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    move.l d0,#5\n__asmline 0\n",
                "line 42: asm { ... }: 'move' can't use an immediate ('#5') as its destination in 'move.l d0,#5'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nmove.l (d0,d1\n__asmline 0\n", "line 8: asm { ... }:", "parse error inside a mapped asm block");
    expectError("__asmline 3\nbra away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'bra away'",
                "pass-two error inside a mapped asm block");
    expectError("__asmline 5\nfrob d0\n__asmline 0\n", "line 5: asm { ... }: unknown instruction 'frob' in 'frob d0'",
                "unknown mnemonic inside a mapped asm block");
    expectBytes("__asmline 9\nnop ; comment\n__asmline 0\nrts\n", {0x4E, 0x71, 0x4E, 0x75}, "__asmline emits no bytes");
    try {
        rcc::assembleM68k("__asmline 7\nnop\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

// The 68010 superset: MOVE from CCR, RTD, MOVEC (SFC/DFC/USP/VBR, both directions, Dn and An),
// MOVES (both directions, all three sizes, and a displacement addressing mode to check extension-
// word order), and BKPT. Every expected byte sequence here was cross-checked against GNU
// m68k-elf-as 2.47 (`-m68010`) assembling the identical source, disassembled with objcopy -O
// binary (not objdump, whose m68k decoder in this build doesn't recognize these instructions).
void testM68010Extensions() {
    // MOVE from CCR (0x42C0 | ea; the existing MOVE to CCR, 0x44C0, is unaffected and already
    // covered by the main manifest).
    expectBytesCpu("move ccr,d0\n", rcc::M68kCpu::M68010, {0x42, 0xC0}, "move ccr,d0");
    expectBytesCpu("move ccr,(a0)\n", rcc::M68kCpu::M68010, {0x42, 0xD0}, "move ccr,(a0)");
    expectErrorCpu("move ccr,d0\n", rcc::M68kCpu::M68000, "68010", "move ccr,d0 on 68000");

    // RTD #<disp16>: 0x4E74 then the displacement word, verbatim (not negated or scaled).
    expectBytesCpu("rtd #4\n", rcc::M68kCpu::M68010, {0x4E, 0x74, 0x00, 0x04}, "rtd #4");
    expectBytesCpu("rtd #-8\n", rcc::M68kCpu::M68010, {0x4E, 0x74, 0xFF, 0xF8}, "rtd #-8");
    expectBytesCpu("rtd #32767\n", rcc::M68kCpu::M68010, {0x4E, 0x74, 0x7F, 0xFF}, "rtd #32767");
    expectBytesCpu("rtd #-32768\n", rcc::M68kCpu::M68010, {0x4E, 0x74, 0x80, 0x00}, "rtd #-32768");
    expectErrorCpu("rtd #32768\n", rcc::M68kCpu::M68010, "out of range", "rtd displacement too large");

    // BKPT #<0..7>: 0x4848 | vector.
    expectBytesCpu("bkpt #0\n", rcc::M68kCpu::M68010, {0x48, 0x48}, "bkpt #0");
    expectBytesCpu("bkpt #5\n", rcc::M68kCpu::M68010, {0x48, 0x4D}, "bkpt #5");
    expectBytesCpu("bkpt #7\n", rcc::M68kCpu::M68010, {0x48, 0x4F}, "bkpt #7");
    expectErrorCpu("bkpt #8\n", rcc::M68kCpu::M68010, "out of range", "bkpt vector too large");

    // MOVEC Rc,Rn (0x4E7A) and Rn,Rc (0x4E7B); extension word bit15 Dn(0)/An(1), bits14-12
    // register, bits11-0 control-register code (SFC=0x000, DFC=0x001, USP=0x800, VBR=0x801).
    expectBytesCpu("movec vbr,d0\n", rcc::M68kCpu::M68010, {0x4E, 0x7A, 0x08, 0x01}, "movec vbr,d0");
    expectBytesCpu("movec a1,vbr\n", rcc::M68kCpu::M68010, {0x4E, 0x7B, 0x98, 0x01}, "movec a1,vbr");
    expectBytesCpu("movec usp,d2\n", rcc::M68kCpu::M68010, {0x4E, 0x7A, 0x28, 0x00}, "movec usp,d2");
    expectBytesCpu("movec d3,usp\n", rcc::M68kCpu::M68010, {0x4E, 0x7B, 0x38, 0x00}, "movec d3,usp");
    expectBytesCpu("movec sfc,d4\n", rcc::M68kCpu::M68010, {0x4E, 0x7A, 0x40, 0x00}, "movec sfc,d4");
    expectBytesCpu("movec d5,sfc\n", rcc::M68kCpu::M68010, {0x4E, 0x7B, 0x50, 0x00}, "movec d5,sfc");
    expectBytesCpu("movec dfc,a0\n", rcc::M68kCpu::M68010, {0x4E, 0x7A, 0x80, 0x01}, "movec dfc,a0");
    expectBytesCpu("movec a2,dfc\n", rcc::M68kCpu::M68010, {0x4E, 0x7B, 0xA0, 0x01}, "movec a2,dfc");
    expectErrorCpu("movec d0,d1\n", rcc::M68kCpu::M68010, "SFC, DFC, USP or VBR", "movec with no control register");

    // MOVES Rn,<ea> and <ea>,Rn: opcode 0x0E00 | size<<6 | the memory operand's own ea field;
    // extension word bit15 Dn/An, bits14-12 register, bit11 direction (1 = register to memory).
    expectBytesCpu("moves.b d0,(a0)\n", rcc::M68kCpu::M68010, {0x0E, 0x10, 0x08, 0x00}, "moves.b d0,(a0)");
    expectBytesCpu("moves.w d1,(a1)\n", rcc::M68kCpu::M68010, {0x0E, 0x51, 0x18, 0x00}, "moves.w d1,(a1)");
    expectBytesCpu("moves.l d2,(a2)\n", rcc::M68kCpu::M68010, {0x0E, 0x92, 0x28, 0x00}, "moves.l d2,(a2)");
    expectBytesCpu("moves.b (a3),d3\n", rcc::M68kCpu::M68010, {0x0E, 0x13, 0x30, 0x00}, "moves.b (a3),d3");
    expectBytesCpu("moves.w (a4),d4\n", rcc::M68kCpu::M68010, {0x0E, 0x54, 0x40, 0x00}, "moves.w (a4),d4");
    expectBytesCpu("moves.l (a5),d5\n", rcc::M68kCpu::M68010, {0x0E, 0x95, 0x50, 0x00}, "moves.l (a5),d5");
    expectBytesCpu("moves.l a0,(a1)\n", rcc::M68kCpu::M68010, {0x0E, 0x91, 0x88, 0x00}, "moves.l a0,(a1)");
    expectBytesCpu("moves.l (a2),a3\n", rcc::M68kCpu::M68010, {0x0E, 0x92, 0xB0, 0x00}, "moves.l (a2),a3");
    // d16(An): the register/direction extension word comes before the ea's own displacement word.
    expectBytesCpu("moves.l 100(a0),d0\n", rcc::M68kCpu::M68010, {0x0E, 0xA8, 0x00, 0x00, 0x00, 0x64},
                   "moves.l 100(a0),d0");
    expectBytesCpu("moves.w d1,200(a2)\n", rcc::M68kCpu::M68010, {0x0E, 0x6A, 0x18, 0x00, 0x00, 0xC8},
                   "moves.w d1,200(a2)");
    expectErrorCpu("moves.l d0,d1\n", rcc::M68kCpu::M68010, "one register and one memory operand",
                   "moves with two registers");
    expectErrorCpu("moves.l (a0),(a1)\n", rcc::M68kCpu::M68010, "one register and one memory operand",
                   "moves with two memory operands");

    // Every one of these mnemonics is still rejected on the 68000, with the same message the
    // main manifest (tests/isa/m68k.txt, the "out-of-scope" entries) already checks.
    expectErrorCpu("rtd #4\n", rcc::M68kCpu::M68000, "68010", "rtd on 68000");
    expectErrorCpu("movec vbr,d0\n", rcc::M68kCpu::M68000, "68010", "movec on 68000");
    expectErrorCpu("moves.l d0,(a0)\n", rcc::M68kCpu::M68000, "68010", "moves on 68000");
    expectErrorCpu("bkpt #0\n", rcc::M68kCpu::M68000, "68010", "bkpt on 68000");

    // A plain 68000 instruction encodes identically under the 68010 variant - the delta is
    // additive, nothing already-accepted changes meaning or encoding.
    expectBytesCpu("move.l #5,d0\n", rcc::M68kCpu::M68010, {0x20, 0x3C, 0x00, 0x00, 0x00, 0x05},
                   "plain 68000 instruction under the 68010 variant");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/m68k.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testReservedOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        testM68010Extensions();
        std::cout << "m68k_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "m68k_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
