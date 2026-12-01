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
        std::cout << "m68k_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "m68k_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
