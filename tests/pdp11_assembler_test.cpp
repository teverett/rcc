#include "codegen/pdp11/Pdp11Assembler.h"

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

// The little-endian 16-bit words of an image, as space-separated 6-digit octal.
std::string wordsOf(const std::string &image) {
    std::string bytes = image;
    if (bytes.size() % 2) bytes.push_back('\0');
    std::string out;
    for (size_t i = 0; i < bytes.size(); i += 2) {
        unsigned w = static_cast<unsigned char>(bytes[i]) | (static_cast<unsigned char>(bytes[i + 1]) << 8);
        std::ostringstream o;
        o.width(6);
        o.fill('0');
        o << std::oct << w;
        if (!out.empty()) out += " ";
        out += o.str();
    }
    return out;
}

void expectWords(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = wordsOf(rcc::assemblePdp11(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assemblePdp11(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/pdp11.txt: `mnemonic | form | variant | example | words`, where the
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
        collect([&] { expectWords(asmText, last, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked >= 1800, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 80, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testForwardReferences() {
    expectWords("br later\nnop\nlater: halt\n", "000401 000240 000000", "forward branch");
    expectWords("jsr pc,sub\nhalt\nsub: rts pc\n", "004767 000002 000000 000207", "forward call");
    expectWords("mov #tab+2,r0\ntab: dw 5,6\n", "012700 000006 000005 000006", "forward immediate address");
}

void testErrorLines() {
    expectError("__asmline 12\n   mov r1,r2\n   movl r0,r1\n__asmline 0\n",
                "line 13: asm { ... }: unknown instruction 'movl' in 'movl r0,r1'", "C source line of an unknown mnemonic");
    expectError("__asmline 7\n   spl 9\n__asmline 0\n", "line 7: asm { ... }: 'spl' operand 9 is outside 0..7 in 'spl 9'",
                "C source line of a range error");
    expectError("__asmline 30\n\n   mov #(3,r0\n__asmline 0\n", "line 31: asm { ... }: missing ')'",
                "C source line of a syntax error");
    expectError("mov nowhere,r0\n", "undefined symbol 'nowhere' in 'mov nowhere,r0'", "generated code names the text");
}

// Separate compilation: a same-object absolute address needs a ".." base-shift relocation, an
// external one a relocation naming the symbol, and a PC-relative reference a kPdp11RelocRel16
// relocation holding its addend; every name must appear in the symbol table.
void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assemblePdp11Object(
        "org 0\nstart: mov #data,r0\nmov ext+4,r1\njsr pc,start\ndata: dw start\n");
    bool sawBase = false, sawExt = false;
    for (const auto &s : obj.symbols) {
        if (s.name == ".." && !s.isDefined) sawBase = true;
        if (s.name == "ext" && !s.isDefined) sawExt = true;
    }
    require(sawBase, "'..' missing from the object's symbol table");
    require(sawExt, "'ext' missing from the object's symbol table");
    require(obj.relocations.size() == 4, "expected 4 relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].symbolName == ".." && obj.relocations[0].offset == 2 &&
                obj.relocations[0].type == rcc::kPdp11RelocAbs16,
            "immediate label relocation");
    require(obj.relocations[1].symbolName == "ext" && obj.relocations[1].offset == 6 &&
                obj.relocations[1].type == rcc::kPdp11RelocRel16,
            "external PC-relative relocation");
    require(obj.relocations[2].symbolName == "start" && obj.relocations[2].offset == 10 &&
                obj.relocations[2].type == rcc::kPdp11RelocRel16,
            "same-object PC-relative relocation");
    require(obj.relocations[3].symbolName == ".." && obj.relocations[3].offset == 12, "data word relocation");
    require(wordsOf(std::string(obj.textBytes.begin(), obj.textBytes.end())) ==
                "012700 000014 016701 000004 004767 000000 000000",
            "object text: " + wordsOf(std::string(obj.textBytes.begin(), obj.textBytes.end())));

    rcc::ObjectFile plain = rcc::assemblePdp11Object("org 0\nmov #5,r0\nn = 7\nmov #n,r1\nl: br l\n");
    require(plain.relocations.empty(), "a numeric operand, equate or branch must not be relocated");
    try {
        rcc::assemblePdp11Object("org 0\nbr ext\n");
        throw std::runtime_error("a branch to an external symbol assembled");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("must be a label in this object") != std::string::npos, e.what());
    }
}

void testDebugMap() {
    std::string map = rcc::assemblePdp11DebugMap("org 4096\nfn_main: __line 3\nmov #0,r0\n__line 4\nrts pc\ng_x: dw 0\n",
                                                 "a.c", {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 a.c\nSYM 4096 main FUNC\nSYM 4102 x DATA\nLINE 4096 1 3\nLINE 4100 1 4\n", "debug map:\n" + map);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/pdp11.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testForwardReferences();
        testErrorLines();
        testObjectRelocations();
        testDebugMap();
        std::cout << "pdp11_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "pdp11_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
