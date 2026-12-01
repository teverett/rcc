#include "codegen/vax/VaxAssembler.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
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

// An image's bytes as space-separated two-digit lowercase hex.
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
    std::string got = hexOf(rcc::assembleVax(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleVax(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/vax.txt: `mnemonic | form | variant | example | bytes`, where the
// example's lines are separated by " / " and a rejected entry's last field is
// `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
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
        collect([&] { expectBytes(asmText, last, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked >= 800, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 80, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testForwardReferences() {
    expectBytes("brb later\nnop\nlater: halt\n", "11 01 01 00", "forward branch");
    expectBytes("jsb sub\nhalt\nsub: rsb\n", "16 ef 01 00 00 00 00 05", "forward jsb picks a longword displacement");
    expectBytes("sub: rsb\njsb sub\n", "05 16 af fc", "backward jsb picks a byte displacement");
    expectBytes("movl #tab+4,r0\ntab: .long 5,6\n", "d0 8f 0b 00 00 00 50 05 00 00 00 06 00 00 00",
                "forward immediate address");
    expectBytes("movl n(r1),r0\nn = 8\n", "d0 e1 08 00 00 00 50", "a displacement defined later stays a longword");
    expectBytes("n = 8\nmovl n(r1),r0\n", "d0 a1 08 50", "a displacement defined earlier is a byte");
    expectBytes("movl #n,r0\nn = 8\n", "d0 8f 08 00 00 00 50", "an immediate defined later stays full size");
}

void testErrorLines() {
    expectError("__asmline 12\n   movl r1,r2\n   mov r0,r1\n__asmline 0\n",
                "line 13: asm { ... }: unknown instruction 'mov' in 'mov r0,r1'", "C source line of an unknown mnemonic");
    expectError("__asmline 7\n   movb #256,r0\n__asmline 0\n", "line 7: asm { ... }: operand 1 of 'movb' ('#256')",
                "C source line of a range error");
    expectError("__asmline 30\n\n   movl #(3,r0\n__asmline 0\n", "line 31: asm { ... }: missing ')'",
                "C source line of a syntax error");
    expectError("movl nowhere,r0\n", "undefined symbol 'nowhere' in 'movl nowhere,r0'", "generated code names the text");
}

uint32_t le32(const std::vector<uint8_t> &b, size_t at) {
    return static_cast<uint32_t>(b[at]) | static_cast<uint32_t>(b[at + 1]) << 8 | static_cast<uint32_t>(b[at + 2]) << 16 |
           static_cast<uint32_t>(b[at + 3]) << 24;
}

// Separate compilation: a same-object absolute address needs a ".." base-shift relocation, an
// external one a relocation naming the symbol, and a symbolic PC-relative reference a
// kVaxRelocRel32 relocation holding its addend; every name must appear in the symbol table.
void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleVaxObject(
        "org 0\nstart: movl #data,r0\nmovl ext+4,r1\njsb start\nmovl @#ext-8,r2\ndata: .long start\n");
    bool sawBase = false, sawExt = false;
    for (const auto &s : obj.symbols) {
        if (s.name == ".." && !s.isDefined) sawBase = true;
        if (s.name == "ext" && !s.isDefined) sawExt = true;
    }
    require(sawBase, "'..' missing from the object's symbol table");
    require(sawExt, "'ext' missing from the object's symbol table");
    require(obj.relocations.size() == 5, "expected 5 relocations, got " + std::to_string(obj.relocations.size()));
    const auto &r = obj.relocations;
    require(r[0].symbolName == ".." && r[0].offset == 2 && r[0].type == rcc::kVaxRelocAbs32, "immediate label relocation");
    require(r[1].symbolName == "ext" && r[1].offset == 9 && r[1].type == rcc::kVaxRelocRel32, "external PC-relative relocation");
    require(le32(obj.textBytes, 9) == 4, "external PC-relative addend");
    require(r[2].symbolName == "start" && r[2].offset == 16 && r[2].type == rcc::kVaxRelocRel32, "same-object PC-relative relocation");
    require(le32(obj.textBytes, 16) == 0, "same-object PC-relative addend");
    require(r[3].symbolName == "ext" && r[3].offset == 22 && r[3].type == rcc::kVaxRelocAbs32, "external absolute relocation");
    require(le32(obj.textBytes, 22) == 0xFFFFFFF8u, "external absolute addend");
    require(r[4].symbolName == ".." && r[4].offset == 27 && le32(obj.textBytes, 27) == 0, "data longword relocation");

    rcc::ObjectFile plain = rcc::assembleVaxObject("org 0\nmovl #5,r0\nn = 7\nmovl #n,r1\nl: brb l\na: .word l-a\n.long a-l\n");
    require(plain.relocations.empty(), "a numeric operand, equate, label difference or branch must not be relocated");
    for (const char *bad : {"org 0\nbrb ext\n", "org 0\nmovl B^ext,r0\n", "org 0\nmovl #8-ext,r0\n", "org 0\nmovl 0x1000,r0\n",
                            "org 0\nmovl #e1+e2,r0\n", "org 0\n.long 4-ext\n"}) {
        try {
            rcc::assembleVaxObject(bad);
            throw std::runtime_error(std::string("assembled: ") + bad);
        } catch (const std::runtime_error &e) {
            require(std::string(e.what()).find("VaxAssembler") != std::string::npos, e.what());
        }
    }
}

void testDebugMap() {
    std::string map = rcc::assembleVaxDebugMap("org 4096\nfn_main: __line 3\nmovl #0,r0\n__line 4\nret\ng_x: .long 0\n",
                                               "a.c", {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 a.c\nSYM 4096 main FUNC\nSYM 4100 x DATA\nLINE 4096 1 3\nLINE 4099 1 4\n", "debug map:\n" + map);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/vax.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testForwardReferences();
        testErrorLines();
        testObjectRelocations();
        testDebugMap();
        std::cout << "vax_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "vax_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
