#include "codegen/pdp10/Pdp10Assembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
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

std::string octal12(uint64_t w) {
    std::ostringstream o;
    o.width(12);
    o.fill('0');
    o << std::oct << w;
    return o.str();
}

// The 36-bit words of a raw image (5 bytes per word), as space-separated 12-digit octal.
std::string wordsOf(const std::string &image) {
    require(image.size() % 5 == 0, "raw image length " + std::to_string(image.size()) + " isn't a multiple of 5");
    std::string out;
    for (size_t i = 0; i < image.size(); i += 5) {
        uint64_t w = static_cast<uint64_t>(static_cast<unsigned char>(image[i]) & 0xF) << 32;
        for (size_t k = 1; k < 5; k++) w |= static_cast<uint64_t>(static_cast<unsigned char>(image[i + k])) << (8 * (4 - k));
        if (!out.empty()) out += " ";
        out += octal12(w);
    }
    return out;
}

void expectWords(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = wordsOf(rcc::assemblePdp10(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assemblePdp10(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/pdp10.txt: `mnemonic | form | models | example | word(s)`, where the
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
        std::string label = "manifest '" + trim(raw) + "'";
        if (last.rfind("REJECT", 0) == 0) {
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        collect([&] { expectWords(asmText, last, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked >= 500, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 70, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testForwardReferences() {
    expectWords("jrst later\nlater: halt\n", "254000000001 254200000000", "forward jump");
    expectWords("move 1,i cell\ncell: dw 5\n", "200060000001 000000000005", "forward indirect");
    expectWords("xwd tab,tab+1\ntab: dw 0\n", "000001000002 000000000000", "xwd with labels");
}

void testErrorLines() {
    expectError("__asmline 12\n   move 1,2\n   jms 5\n__asmline 0\n", "line 13: asm { ... }: unknown instruction 'jms' in 'jms 5'",
                "C source line of an unknown mnemonic");
    expectError("__asmline 7\n   move 20,0\n__asmline 0\n", "line 7: asm { ... }: 'move': accumulator 20 out of range",
                "C source line of a range error");
    expectError("__asmline 30\n\n   move 1,[3+\n__asmline 0\n", "line 31: asm { ... }: syntax error",
                "C source line of a syntax error");
    expectError("move 1,nowhere\n", "undefined symbol 'nowhere' in 'move 1,nowhere'", "generated code names the text");
}

// Separate compilation: a same-object address needs a ".." base-shift relocation and an
// external one a relocation naming the symbol; both must appear in the symbol table so every
// object format can write them.
void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assemblePdp10Object("org 0\nstart: move 1,data\nmove 2,ext+3\ndata: dw start\n");
    bool sawBase = false, sawExt = false;
    for (const auto &s : obj.symbols) {
        if (s.name == ".." && !s.isDefined) sawBase = true;
        if (s.name == "ext" && !s.isDefined) sawExt = true;
    }
    require(sawBase, "'..' missing from the object's symbol table");
    require(sawExt, "'ext' missing from the object's symbol table");
    require(obj.relocations.size() == 3, "expected 3 relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].symbolName == ".." && obj.relocations[0].offset == 0, "first relocation");
    require(obj.relocations[1].symbolName == "ext" && obj.relocations[1].offset == 5, "second relocation");
    require(obj.relocations[2].symbolName == ".." && obj.relocations[2].offset == 10, "third relocation");
    require(wordsOf(std::string(obj.textBytes.begin(), obj.textBytes.end())) ==
                "200040000002 200100000003 000000000000",
            "object text");

    rcc::ObjectFile plain = rcc::assemblePdp10Object("org 0\nmove 1,5\nn = 7\nmovei 2,n\n");
    require(plain.relocations.empty(), "a numeric operand or equate must not be relocated");
    try {
        rcc::assemblePdp10Object("org 0\na: xwd a,0\n");
        throw std::runtime_error("a relocatable left half assembled");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("left half can't be relocated") != std::string::npos, e.what());
    }
}

void testDebugMap() {
    std::string map = rcc::assemblePdp10DebugMap("org 010000\nfn_main: __line 3\nmovei 1,0\n__line 4\npopj 15,0\ng_x: dw 0\n",
                                                 "a.c", {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 a.c\nSYM 4096 main FUNC\nSYM 4098 x DATA\nLINE 4096 1 3\nLINE 4097 1 4\n", "debug map:\n" + map);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/pdp10.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testForwardReferences();
        testErrorLines();
        testObjectRelocations();
        testDebugMap();
        std::cout << "pdp10_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "pdp10_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
