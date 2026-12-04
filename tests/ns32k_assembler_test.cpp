#include "codegen/ns32k/NS32kAssembler.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::vector<std::string> failures;

void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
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

std::string hexOf(const std::string &image) {
    std::string out;
    char buf[4];
    for (unsigned char c : image) {
        std::snprintf(buf, sizeof buf, "%02x", c);
        if (!out.empty()) out += " ";
        out += buf;
    }
    return out;
}

void expectBytes(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = hexOf(rcc::assembleNs32k(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleNs32k(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/ns32k.txt: `mnemonic | form | variant | example | bytes`, where the
// example's lines are separated by " / " and a rejected entry's last field is
// `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected, std::set<std::string> &mnemonics) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() == 5, "malformed manifest line: " + raw);
        std::string asmText;
        for (const auto &l : split(trim(parts[3]), " / ")) asmText += trim(l) + "\n";
        std::string last = trim(parts[4]);
        std::string label = "manifest '" + trim(raw).substr(0, 200) + "'";
        if (last.rfind("REJECT", 0) == 0) {
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        mnemonics.insert(trim(parts[0]));
        collect([&] { expectBytes(asmText, last, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked >= 2500, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 50, "manifest had only " + std::to_string(rejected) + " rejected entries");
    require(mnemonics.size() >= 390, "manifest covered only " + std::to_string(mnemonics.size()) + " mnemonics");
    return checked;
}

// Branch and displacement sizes settle across layout passes: a forward reference starts at one
// byte and grows only as far as its final distance needs.
void testLayout() {
    std::string pad;
    for (int i = 0; i < 70; i++) pad += "nop\n";
    std::string got = hexOf(rcc::assembleNs32k("br far\n" + pad + "far: nop\n"));
    require(got.rfind("ea 80 49 a2", 0) == 0, "a 73-byte forward branch takes a word displacement: " + got.substr(0, 20));
    got = hexOf(rcc::assembleNs32k("beq near\nnop\nnear: nop\n"));
    require(got == "0a 03 a2 a2", "a short forward branch keeps a byte displacement: " + got);
    got = hexOf(rcc::assembleNs32k("movd n(r1), r0\nn = 100\n"));
    require(got == "17 48 80 64", "an equate defined later sizes its displacement from its value: " + got);
    got = hexOf(rcc::assembleNs32k("acbd -1, r4, top\ntop: nop\n"));
    require(got == "cf 27 03 a2", "ACB's branch displacement is relative to the ACB itself: " + got);
    std::string chain;
    for (int i = 0; i < 20; i++) chain += "br l" + std::to_string(i) + "\n";
    for (int i = 0; i < 20; i++) chain += "l" + std::to_string(i) + ": nop\n";
    got = hexOf(rcc::assembleNs32k(chain));
    require(got.substr(0, 5) == "ea 28", "chained forward branches settle at byte displacements: " + got.substr(0, 20));
}

void testErrorLines() {
    expectError("__asmline 12\n   movd r1, r2\n   mov r0, r1\n__asmline 0\n",
                "line 13: asm { ... }: unknown instruction 'mov' in 'mov r0, r1'", "C source line of an unknown mnemonic");
    expectError("__asmline 7\n   movb $256, r0\n__asmline 0\n", "line 7: asm { ... }: operand 1 of 'movb' ('$256')",
                "C source line of a range error");
    expectError("__asmline 30\n\n   movd $3+, r0\n__asmline 0\n", "line 31: asm { ... }: missing value",
                "C source line of a syntax error");
    expectError("l: nop\nl: nop\n", "'l' is defined more than once", "duplicate label");
    expectError("r3: nop\n", "'r3' can't be a label", "register name as a label");
    expectError("nop\norg 10\n", "'org' must come before the first byte", "late org");
}

std::vector<uint8_t> bytesAt(const std::vector<uint8_t> &b, size_t at, size_t n) {
    return std::vector<uint8_t>(b.begin() + static_cast<long>(at), b.begin() + static_cast<long>(at + n));
}

uint32_t le32(const std::vector<uint8_t> &b, size_t at) {
    return static_cast<uint32_t>(b[at]) | static_cast<uint32_t>(b[at + 1]) << 8 | static_cast<uint32_t>(b[at + 2]) << 16 |
           static_cast<uint32_t>(b[at + 3]) << 24;
}

// Separate compilation: an absolute address of a same-object label needs a ".." base-shift
// relocation, an external one a relocation naming the symbol, each holding its addend in the
// field's own encoding; a PC-relative reference to another object holds addend plus the field's
// offset from the instruction's first byte.
void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleNs32kObject(
        "org 0\nstart: movd $data, r0\nmovd @other+4, r1\nbsr other\naddr start, r2\njsr @start\ndata: dw start, other-8\n");
    bool sawBase = false, sawExt = false;
    for (const auto &s : obj.symbols) {
        if (s.name == ".." && !s.isDefined) sawBase = true;
        if (s.name == "other" && !s.isDefined) sawExt = true;
    }
    require(sawBase, "'..' missing from the object's symbol table");
    require(sawExt, "'other' missing from the object's symbol table");
    const auto &r = obj.relocations;
    require(r.size() == 6, "expected 6 relocations, got " + std::to_string(r.size()));
    // movd $data,r0: 2 opcode bytes, then the 4-byte big-endian immediate.
    require(r[0].symbolName == ".." && r[0].offset == 2 && r[0].type == rcc::kNs32kRelocImm32, "immediate label relocation");
    require(obj.textBytes[5] == 26, "immediate addend is data's offset (26)");
    // movd @other+4,r1 at 6: absolute displacement at 8.
    require(r[1].symbolName == "other" && r[1].offset == 8 && r[1].type == rcc::kNs32kRelocDisp32, "external absolute relocation");
    require(bytesAt(obj.textBytes, 8, 4) == std::vector<uint8_t>({0xC0, 0, 0, 4}), "external absolute addend");
    // bsr other at 12: displacement at 13, addend 0 + 1 (the field's offset in the instruction).
    require(r[2].symbolName == "other" && r[2].offset == 13 && r[2].type == rcc::kNs32kRelocPcDisp32, "external PC-relative relocation");
    require(bytesAt(obj.textBytes, 13, 4) == std::vector<uint8_t>({0xC0, 0, 0, 1}), "external PC-relative addend");
    // addr start,r2 at 17 is PC-relative within the object: no relocation, displacement -17.
    require(bytesAt(obj.textBytes, 19, 1) == std::vector<uint8_t>({0x6F}), "same-object PC-relative displacement");
    // jsr @start at 20: absolute, relocated against "..".
    require(r[3].symbolName == ".." && r[3].offset == 22 && r[3].type == rcc::kNs32kRelocDisp32, "same-object absolute relocation");
    require(r[4].symbolName == ".." && r[4].offset == 26 && r[4].type == rcc::kNs32kRelocAbs32 && le32(obj.textBytes, 26) == 0,
            "data double word relocation");
    require(r[5].symbolName == "other" && r[5].offset == 30 && le32(obj.textBytes, 30) == 0xFFFFFFF8u, "external data addend");

    rcc::ObjectFile plain = rcc::assembleNs32kObject("org 0\nmovd $5, r0\nn = 7\nmovd $n, r1\nl: br l\na: dh l-a\ndw a-l\n");
    require(plain.relocations.empty(), "a numeric operand, equate, label difference or branch must not be relocated");
    for (const char *bad : {"org 0\nmovd 0x1000, r0\nmovd *+0, r0\nmovb $other, r0\n", "org 0\nmovb $other, r0\n",
                            "org 0\nmovd $8-other, r0\n", "org 0\nmovd $e1+e2, r0\n", "org 0\ndw 4-other\n",
                            "org 0\nenter [], other\n", "org 0\nbr 100\n"}) {
        try {
            rcc::assembleNs32kObject(bad);
            throw std::runtime_error(std::string("assembled: ") + bad);
        } catch (const std::runtime_error &e) {
            require(std::string(e.what()).find("NS32kAssembler") != std::string::npos, e.what());
        }
    }
}

void testDisplacementHelpers() {
    struct Case {
        int64_t v;
        int n;
        std::vector<uint8_t> bytes;
    };
    const Case cases[] = {{0, 1, {0x00}},         {-1, 1, {0x7F}},          {63, 1, {0x3F}},       {-64, 1, {0x40}},
                          {64, 2, {0x80, 0x40}},  {-8192, 2, {0xA0, 0x00}}, {8191, 2, {0x9F, 0xFF}},
                          {8192, 4, {0xC0, 0x00, 0x20, 0x00}},              {-0x1F000000, 4, {0xE1, 0, 0, 0}},
                          {0x1FFFFFFF, 4, {0xDF, 0xFF, 0xFF, 0xFF}}};
    for (const Case &c : cases) {
        require(rcc::encodeNs32kDisplacement(c.v, c.n) == c.bytes, "encode " + std::to_string(c.v));
        int len = 0;
        require(rcc::decodeNs32kDisplacement(c.bytes, 0, &len) == c.v && len == c.n, "decode " + std::to_string(c.v));
    }
    for (int64_t bad : {int64_t{64}, int64_t{-65}}) {
        try {
            rcc::encodeNs32kDisplacement(bad, 1);
            throw std::logic_error("encoded " + std::to_string(bad) + " in one byte");
        } catch (const std::runtime_error &) {
        }
    }
}

void testDebugMap() {
    std::string map = rcc::assembleNs32kDebugMap("org 4096\nfn_main: __line 3\nmovqd 0, r0\n__line 4\nret 0\ng_x: dw 0\n",
                                                 "a.c", {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 a.c\nSYM 4096 main FUNC\nSYM 4100 x DATA\nLINE 4096 1 3\nLINE 4098 1 4\n", "debug map:\n" + map);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/ns32k.txt";
    try {
        int rejected = 0;
        std::set<std::string> mnemonics;
        int checked = testManifest(manifest, rejected, mnemonics);
        testLayout();
        testErrorLines();
        testObjectRelocations();
        testDisplacementHelpers();
        testDebugMap();
        std::cout << "ns32k_assembler_test: " << checked << " encodings of " << mnemonics.size() << " mnemonics and "
                  << rejected << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "ns32k_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
