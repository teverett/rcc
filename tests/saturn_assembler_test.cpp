#include "codegen/saturn/SaturnAssembler.h"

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

std::string hexBytes(const std::string &bytes) {
    std::string out;
    for (unsigned char b : bytes) {
        char buf[4];
        std::snprintf(buf, sizeof(buf), "%02X", b);
        if (!out.empty()) out += " ";
        out += buf;
    }
    return out;
}

void expectBytes(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = hexBytes(rcc::assembleSaturn(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label,
                 bool allowExternal = false) {
    try {
        rcc::assembleSaturn(asmText, allowExternal);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/saturn.txt: `mnemonic | opcode | form | C use | example... | bytes`, where the
// example's lines are separated by " | " and a rejected entry's last field is `REJECT <error text>`.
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
        std::string label = "manifest '" + trim(raw) + "'";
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
    require(checked >= 196, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 80, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testErrorLines() {
    expectError("__asmline 12\n   mov a, 1\n   lda 5\n__asmline 0\n",
                "line 13: asm { ... }: unknown instruction 'lda' in 'lda 5'", "C source line of an asm error");
    expectError("__asmline 7\n   shl a, 40\n__asmline 0\n",
                "line 7: asm { ... }: 'shl count' value 40 is out of range (0 to 31) in 'shl a, 40'",
                "C source line of a range error");
    expectError("__asmline 3\n\n   goto nowhere\n__asmline 0\n", "line 4: asm { ... }: undefined symbol 'nowhere'",
                "blank line counted");
    expectError("__asmline 20\n   x: halt\n   x: halt\n__asmline 0\n",
                "line 21: asm { ... }: symbol 'x' is defined more than once in 'x: halt'", "duplicate label line");
    expectError("halt\n   frob\n", "unknown instruction 'frob'", "outside an asm block");
    expectBytes("__asmline 5\n   halt\n__asmline 0\nrtn\n", "00 14", "__asmline emits no bytes");
}

// An external symbol becomes an additive relocation, so the addend after it survives the link; an
// equate is a plain constant and is never relocated or exported.
void testExternalRelocations() {
    rcc::ObjectFile obj = rcc::assembleSaturnObject("ld a, [ext+8]\nst [ext-4+12], a\ngoto local\nlocal: halt\n");
    require(obj.relocations.size() == 3, "expected 3 relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].symbolName == "ext" && obj.relocations[0].offset == 3, "ld relocation");
    require(obj.relocations[1].symbolName == "ext" && obj.relocations[1].offset == 9, "st relocation");
    require(obj.relocations[2].symbolName == ".." && obj.relocations[2].offset == 16, "local label base shift");
    require(static_cast<unsigned char>(obj.textBytes[3]) == 8, "ld keeps its +8 addend");
    require(static_cast<unsigned char>(obj.textBytes[9]) == 8, "st keeps its -4+12 addend");
    require(static_cast<unsigned char>(obj.textBytes[16]) == 20, "goto keeps the local label's offset");

    rcc::ObjectFile eq = rcc::assembleSaturnObject("n = 5\nmov a, n\ndw n\n");
    require(eq.relocations.empty(), "an equate was relocated");
    for (const auto &s : eq.symbols) require(s.name != "n", "an equate was exported as a symbol");

    expectError("dw ext1+ext2\n", "at most one external symbol", "two externals", true);
    expectError("dw 0-ext\n", "external symbol 'ext' can't be subtracted", "subtracted external", true);
    expectError("x: dw 0-x\n", "a label address can't be subtracted", "subtracted label", true);
    expectError("db ext\n", "'db' can't hold external symbol 'ext'", "external byte", true);
    expectError("shl a, ext\n", "'shl count' can't hold external symbol 'ext'", "external shift count", true);
    expectError("n = ext\n", "equate 'n' can't use external symbol 'ext'", "external equate", true);
    expectError("mov a, r0\n", "'r0' is a real HP Saturn register", "unmodeled register in an object", true);
}

// Whole-program images assemble from `org`, and a label's address is relative to it.
void testOrgAndLabels() {
    expectBytes("org 0x1000\nmov a, x\nx: dw 1\n", "02 00 01 07 10 00 00 01 00 00 00", "label after org");
    expectBytes("org 0x1000\ngosbvl f\nhalt\nf: rtn\n", "13 06 10 00 00 00 14", "call forward");
    expectBytes("dw x\nx: dw 0x7FFFFFFF\n", "04 00 00 00 FF FF FF 7F", "pointer to the next word");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/saturn.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testErrorLines();
        testExternalRelocations();
        testOrgAndLabels();
        std::cout << "saturn_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "saturn_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
