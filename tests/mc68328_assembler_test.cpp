#include "codegen/mc68328/MC68328Assembler.h"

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
    std::string got = rcc::assembleMC68328(asmText);
    require(got == bytes(bs), label + ": got " + hex(got) + "expected " + hex(bytes(bs)));
}

std::string errorOf(const std::function<void()> &assemble) {
    try {
        assemble();
    } catch (const std::runtime_error &e) {
        return e.what();
    }
    return "";
}

void expectError(const std::function<void()> &assemble, const std::string &needle, const std::string &label) {
    std::string msg = errorOf(assemble);
    require(!msg.empty(), label + ": expected an assembly error, but it assembled");
    require(msg.rfind("MC68328Assembler: ", 0) == 0, label + ": error '" + msg + "' lacks the MC68328Assembler prefix");
    require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    expectError([&] { rcc::assembleMC68328(asmText); }, needle, label);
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

// First opcode word of every accepted single-instruction 68000 entry.
std::vector<uint16_t> firstWords;

// Every entry of tests/isa/mc68328.txt: `mnemonic | form | extension | real syntax | example... | bytes`; the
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
            require(ext == "invalid" || ext == "out-of-scope" || ext == "reserved", label + ": a REJECT entry tagged '" + ext + "'");
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        require(ext == "68000" || ext == "rcc" || ext == "reserved", label + ": an accepted entry tagged '" + ext + "'");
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
    // Every MC68000 mnemonic, each condition of the Bcc/DBcc/Scc families separately.
    std::vector<std::string> required = {
        "abcd", "add",  "adda", "addi", "addq", "addx", "and",   "andi",  "asl",   "asr",  "bchg", "bclr",
        "bset", "btst", "bra",  "bsr",  "chk",  "clr",  "cmp",   "cmpa",  "cmpi",  "cmpm", "dbra", "divs",
        "divu", "eor",  "eori", "exg",  "ext",  "jmp",  "jsr",   "lea",   "link",  "lsl",  "lsr",  "move",
        "movea", "movem", "movep", "moveq", "muls", "mulu", "nbcd", "neg", "negx", "nop",  "not",  "or",
        "ori",  "pea",  "reset", "rol", "ror",  "roxl", "roxr",  "rte",   "rtr",   "rts",  "sbcd", "stop",
        "sub",  "suba", "subi", "subq", "subx", "swap", "tas",   "trap",  "trapv", "tst",  "unlk"};
    for (const char *cc : {"t", "f", "hi", "ls", "cc", "cs", "ne", "eq", "vc", "vs", "pl", "mi", "ge", "lt", "gt", "le"}) {
        required.push_back(std::string("db") + cc);
        required.push_back(std::string("s") + cc);
        if (std::string(cc) != "t" && std::string(cc) != "f") required.push_back(std::string("b") + cc);
    }
    for (const auto &m : required) require(mnemonics.count(m), "manifest has no accepted entry for '" + m + "'");
    require(checked > 1800, "manifest had only " + std::to_string(checked) + " accepted entries");
    require(rejected > 700, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// No instruction may produce a reserved line-1010/line-1111 opcode word, and 0x4AFC is ILLEGAL alone.
void testReservedOpcodeSpace() {
    require(firstWords.size() > 1500, "too few opcode words collected");
    int illegal = 0;
    for (uint16_t w : firstWords) {
        require((w >> 12) != 0xA && (w >> 12) != 0xF, "an instruction produced reserved line-A/line-F word " +
                                                           hex(std::string{static_cast<char>(w >> 8), static_cast<char>(w)}));
        if (w == 0x4AFC) illegal++;
    }
    require(illegal == 0, "0x4AFC produced by a non-ILLEGAL entry");
}

void testCodegenSequences() {
    // MC68328Codegen.cpp's whole-program reset vector table and entry, a function frame, and the
    // `jsr (a0)` call through a pointer.
    expectBytes("org 0\n    dc.l 1048576\n    dc.l 8\n_start:\n    move.l #1048576,sp\n    jsr fn_main\nhalt:\n"
                "    bra halt\nfn_main:\n    link a6,#-8\n    move.l 8(a6),d0\n    move.l d0,-4(a6)\n"
                "    move.l d0,-(sp)\n    move.l (sp)+,d1\n    addq.l #4,sp\n    jsr (a0)\n    unlk a6\n    rts\n",
                {0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x2E, 0x7C, 0x00, 0x10, 0x00, 0x00, 0x4E, 0xB9,
                 0x00, 0x00, 0x00, 0x18, 0x60, 0x00, 0xFF, 0xFE, 0x4E, 0x56, 0xFF, 0xF8, 0x20, 0x2E, 0x00, 0x08,
                 0x2D, 0x40, 0xFF, 0xFC, 0x2F, 0x00, 0x22, 0x1F, 0x58, 0x8F, 0x4E, 0x90, 0x4E, 0x5E, 0x4E, 0x75},
                "reset vectors, entry sequence and a function frame");
    // 32-bit multiply from three MULU.W partial products (emitMul32()).
    expectBytes("move.l d0,d2\nswap d2\nmulu.w d1,d2\nmove.l d1,d3\nswap d3\nmulu.w d0,d3\nadd.w d3,d2\n"
                "swap d2\nclr.w d2\nmulu.w d1,d0\nadd.l d2,d0\n",
                {0x24, 0x00, 0x48, 0x42, 0xC4, 0xC1, 0x26, 0x01, 0x48, 0x43, 0xC6, 0xC0, 0xD4, 0x43, 0x48, 0x42,
                 0x42, 0x42, 0xC0, 0xC1, 0xD0, 0x82},
                "multiply sequence");
    // MOVE.L #label,d16(An) (what a local array initializer naming a function emits) stores the
    // label's address; MOVE.L label,d16(An) loads the longword stored there instead.
    expectBytes("org 0x100\nfn_f: rts\nmove.l #fn_f,-8(a6)\n", {0x4E, 0x75, 0x2D, 0x7C, 0x00, 0x00, 0x01, 0x00, 0xFF, 0xF8},
                "function address stored into a frame slot");
    expectBytes("org 0x100\nfn_f: rts\nmove.l fn_f,-8(a6)\n", {0x4E, 0x75, 0x2D, 0x79, 0x00, 0x00, 0x01, 0x00, 0xFF, 0xF8},
                "absolute-long load from a label is a different encoding");
}

void testObjectFile() {
    rcc::ObjectFile obj = rcc::assembleMC68328Object(
        "dc.l 1048576\ndc.l start\nstart: jsr ext\nlea local,a0\nlocal: move.l #local,d0\nmove.l #ext+8,d1\n");
    require(obj.machineType == rcc::kMC68328CoffMachine, "object machine type is the MC68328's own");
    require(obj.relocations.size() == 5, "expected five relocations, got " + std::to_string(obj.relocations.size()));
    const uint32_t offsets[] = {4, 10, 16, 22, 28};
    const char *names[] = {"..", "ext", "..", "..", "ext"};
    for (size_t i = 0; i < 5; i++) {
        require(obj.relocations[i].offset == offsets[i] && obj.relocations[i].symbolName == names[i],
                "relocation " + std::to_string(i) + " is at " + std::to_string(obj.relocations[i].offset) + " for " +
                    obj.relocations[i].symbolName);
        require(obj.relocations[i].type == rcc::kMC68328RelocAbs32, "relocation kind");
    }
    require(static_cast<uint8_t>(obj.textBytes[7]) == 8, "reset vector 1 holds start's object offset");
    require(static_cast<uint8_t>(obj.textBytes[31]) == 8, "ext+8 keeps its addend");

    auto object = [](const std::string &text) { return [text] { rcc::assembleMC68328Object(text); }; };
    expectError(object("bra ext\n"), "branch to external symbol 'ext'", "branch to an external");
    expectError(object("lea ext(pc),a0\n"), "pc-relative reference to external symbol 'ext'", "pc-relative external");
    expectError(object("move.w #ext,d0\n"), "can't refer to external symbol 'ext'", "word immediate of an external");
    expectError(object("move.l #e1+e2,d0\n"), "at most one external symbol", "two externals");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 12\n\n    nop\n    move.l d0,#5\n__asmline 0\n",
                "line 14: asm { ... }: 'move' can't use an immediate ('#5') as its destination in 'move.l d0,#5'",
                "error inside a mapped asm block");
    expectError("__asmline 3\nbra away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'bra away'",
                "pass-two error inside a mapped asm block");
    expectError("__asmline 5\nmovec d0,vbr\n__asmline 0\n", "line 5: asm { ... }: 'movec' is a 68010 instruction",
                "later-CPU instruction inside a mapped asm block");
    expectBytes("__asmline 9\nnop ; comment\n__asmline 0\nrts\n", {0x4E, 0x71, 0x4E, 0x75}, "__asmline emits no bytes");
}

void testDebugMap() {
    std::string map = rcc::assembleMC68328DebugMap("org 0\ndc.l 0\ndc.l fn_main\nfn_main:\n__line 4\nnop\n__line 5\nrts\n"
                                                   "g_x: dc.l 0\n",
                                                   "t.c", {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 t.c\nSYM 8 main FUNC\nSYM 12 x DATA\nLINE 8 1 4\nLINE 10 1 5\n", "debug map:\n" + map);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/mc68328.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testReservedOpcodeSpace();
        testCodegenSequences();
        testObjectFile();
        testAsmLineMapping();
        testDebugMap();
        std::cout << "mc68328_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "mc68328_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
