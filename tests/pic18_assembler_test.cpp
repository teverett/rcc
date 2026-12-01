#include "codegen/pic18/PIC18Assembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::string hex(uint16_t w) {
    std::ostringstream o;
    o << "0x" << std::hex << w;
    return o.str();
}

// The instruction words of an Intel HEX image (two little-endian bytes per word).
std::vector<uint16_t> words(const std::string &ihex) {
    std::vector<uint16_t> out;
    std::istringstream in(ihex);
    std::string rec;
    while (std::getline(in, rec)) {
        if (rec.size() < 11 || rec[0] != ':' || rec.substr(7, 2) != "00") continue;
        size_t n = std::stoul(rec.substr(1, 2), nullptr, 16);
        size_t addr = std::stoul(rec.substr(3, 4), nullptr, 16) / 2;
        for (size_t i = 0; i + 1 < n; i += 2) {
            uint16_t lo = static_cast<uint16_t>(std::stoul(rec.substr(9 + 2 * i, 2), nullptr, 16));
            uint16_t hi = static_cast<uint16_t>(std::stoul(rec.substr(11 + 2 * i, 2), nullptr, 16));
            if (out.size() <= addr + i / 2) out.resize(addr + i / 2 + 1);
            out[addr + i / 2] = static_cast<uint16_t>(lo | (hi << 8));
        }
    }
    return out;
}

std::vector<std::string> failures;

void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
}

std::string join(const std::vector<uint16_t> &ws) {
    std::string s;
    for (uint16_t w : ws) s += (s.empty() ? "" : " ") + hex(w);
    return s.empty() ? "nothing" : s;
}

// The example's last `want.size()` words (an `org` in the example leaves fill words before them).
void expectWords(const std::string &asmText, const std::vector<uint16_t> &want, const std::string &label) {
    std::vector<uint16_t> got = words(rcc::assemblePIC18(asmText));
    require(got.size() >= want.size(), label + ": got " + join(got) + ", expected " + join(want));
    std::vector<uint16_t> tail(got.end() - static_cast<long>(want.size()), got.end());
    require(tail == want, label + ": got " + join(tail) + ", expected " + join(want));
}

void expectError(const std::function<void()> &assemble, const std::string &needle, const std::string &label) {
    try {
        assemble();
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error");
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

// Every entry of tests/isa/pic18.txt: `mnemonic | form | variant | real syntax | example | words`, where the
// example's ` / ` separates lines and a rejected entry's last field is `REJECT <error text>`.
void testManifest(const std::string &path) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0, rejected = 0;
    std::set<std::string> mnemonics;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() == 6, "malformed manifest line: " + raw);
        std::string asmText;
        for (const auto &l : split(trim(parts[4]), " / ")) asmText += l + "\n";
        std::string last = trim(parts[5]);
        std::string label = "manifest '" + trim(raw) + "'";
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError([&] { rcc::assemblePIC18(asmText); }, last.substr(7), label); });
            rejected++;
            continue;
        }
        std::vector<uint16_t> want;
        for (const auto &w : split(last, " ")) want.push_back(static_cast<uint16_t>(std::stoul(w, nullptr, 16)));
        mnemonics.insert(trim(parts[0]));
        collect([&] { expectWords(asmText, want, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(mnemonics.size() == 75, "manifest covers " + std::to_string(mnemonics.size()) + " mnemonics, not 75");
    require(checked >= 400, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 70, "manifest had only " + std::to_string(rejected) + " rejected entries");
    std::cout << "PASS manifest (" << checked << " encodings, " << rejected << " rejections)\n";
}

// Assembles every operand value of every one-word instruction and checks each word against the
// manual's bit fields, and that no two (mnemonic, operands) pairs share a word.
void testOpcodeSpace() {
    std::set<uint16_t> produced;
    auto check = [&](const std::string &text, const std::vector<uint16_t> &want, const std::string &what,
                     bool distinct = true) {
        std::vector<uint16_t> got = words(rcc::assemblePIC18(text));
        require(got == want, what + ": encodings differ from the manual's bit fields");
        if (!distinct) return;
        for (uint16_t w : got) require(produced.insert(w).second, what + ": word " + hex(w) + " is produced twice");
    };
    const std::pair<const char *, uint16_t> fd[] = {
        {"addwfc", 0x08}, {"addwf", 0x09},  {"andwf", 0x05}, {"comf", 0x07},   {"decf", 0x01},  {"decfsz", 0x0B},
        {"dcfsnz", 0x13}, {"incf", 0x0A},   {"incfsz", 0x0F}, {"infsnz", 0x12}, {"iorwf", 0x04}, {"movf", 0x14},
        {"rlcf", 0x0D},   {"rlncf", 0x11},  {"rrcf", 0x0C},  {"rrncf", 0x10},  {"subfwb", 0x15}, {"subwf", 0x17},
        {"subwfb", 0x16}, {"swapf", 0x0E},  {"xorwf", 0x06},
    };
    for (const auto &[m, op] : fd) {
        std::string text;
        std::vector<uint16_t> want;
        for (int d = 0; d < 2; d++) {
            for (int a = 0; a < 2; a++) {
                for (int f = 0; f < 256; f++) {
                    text += std::string(m) + " " + std::to_string(f) + ", " + (d ? "f" : "w") + ", " + std::to_string(a) + "\n";
                    want.push_back(static_cast<uint16_t>((op << 10) | (d << 9) | (a << 8) | f));
                }
            }
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> fa[] = {
        {"cpfslt", 0x30}, {"cpfseq", 0x31}, {"cpfsgt", 0x32}, {"tstfsz", 0x33}, {"setf", 0x34},
        {"clrf", 0x35},   {"negf", 0x36},   {"movwf", 0x37},  {"mulwf", 0x01},
    };
    for (const auto &[m, op] : fa) {
        std::string text;
        std::vector<uint16_t> want;
        for (int a = 0; a < 2; a++) {
            for (int f = 0; f < 256; f++) {
                text += std::string(m) + " " + std::to_string(f) + ", " + (a ? "banked" : "access") + "\n";
                want.push_back(static_cast<uint16_t>((op << 9) | (a << 8) | f));
            }
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> fb[] = {{"btg", 0x7}, {"bsf", 0x8}, {"bcf", 0x9}, {"btfss", 0xA}, {"btfsc", 0xB}};
    for (const auto &[m, op] : fb) {
        std::string text;
        std::vector<uint16_t> want;
        for (int b = 0; b < 8; b++) {
            for (int a = 0; a < 2; a++) {
                for (int f = 0; f < 256; f++) {
                    text += std::string(m) + " " + std::to_string(f) + ", " + std::to_string(b) + ", " + std::to_string(a) + "\n";
                    want.push_back(static_cast<uint16_t>((op << 12) | (b << 9) | (a << 8) | f));
                }
            }
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> lit[] = {{"sublw", 0x08}, {"iorlw", 0x09}, {"xorlw", 0x0A}, {"andlw", 0x0B},
                                                     {"retlw", 0x0C}, {"mullw", 0x0D}, {"movlw", 0x0E}, {"addlw", 0x0F}};
    for (const auto &[m, op] : lit) {
        std::string text;
        std::vector<uint16_t> want;
        for (int k = 0; k < 256; k++) {
            text += std::string(m) + " " + std::to_string(k) + "\n";
            want.push_back(static_cast<uint16_t>((op << 8) | k));
        }
        check(text, want, m);
    }
    {
        std::string text;
        std::vector<uint16_t> want;
        for (int k = 0; k < 16; k++) {
            text += "movlb " + std::to_string(k) + "\n";
            want.push_back(static_cast<uint16_t>(0x0100 | k));
        }
        check(text, want, "movlb");
    }
    // Every 8-bit and 11-bit branch offset, from a branch placed in the middle of program memory.
    const std::pair<const char *, uint16_t> br8[] = {{"bz", 0xE0}, {"bnz", 0xE1}, {"bc", 0xE2}, {"bnc", 0xE3},
                                                     {"bov", 0xE4}, {"bnov", 0xE5}, {"bn", 0xE6}, {"bnn", 0xE7}};
    for (const auto &[m, op] : br8) {
        for (int n = -128; n < 128; n++) {
            std::vector<uint16_t> got = words(rcc::assemblePIC18("org 4000\n" + std::string(m) + " " + std::to_string(4001 + n) + "\n"));
            uint16_t want = static_cast<uint16_t>((op << 8) | (n & 0xFF));
            require(got.back() == want, std::string(m) + " offset " + std::to_string(n) + ": got " + hex(got.back()));
            require(produced.insert(want).second, std::string(m) + ": word " + hex(want) + " is produced twice");
        }
    }
    for (const auto &[m, op] : {std::pair<const char *, uint16_t>{"bra", 0xD000}, {"rcall", 0xD800}}) {
        std::string text = "org 2000\n";
        std::vector<uint16_t> want;
        for (int n = -1024; n < 1024; n++) {
            int at = 2000 + (n + 1024);
            text += std::string(m) + " " + std::to_string(at + 1 + n) + "\n";
            want.push_back(static_cast<uint16_t>(op | (n & 0x7FF)));
        }
        std::vector<uint16_t> got = words(rcc::assemblePIC18(text));
        require(std::vector<uint16_t>(got.begin() + 2000, got.end()) == want, std::string(m) + ": encodings differ");
        for (uint16_t w : want) require(produced.insert(w).second, std::string(m) + ": word " + hex(w) + " is produced twice");
    }
    check("nop\nsleep\nclrwdt\npush\npop\ndaw\nretfie\nretfie 1\nreturn\nreturn fast\nreset\n"
          "tblrd*\ntblrd*+\ntblrd*-\ntblrd+*\ntblwt*\ntblwt*+\ntblwt*-\ntblwt+*\n",
          {0x0000, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0010, 0x0011, 0x0012, 0x0013, 0x00FF, 0x0008, 0x0009,
           0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x000F},
          "implied");
    require(produced.size() == 21 * 1024 + 9 * 512 + 5 * 4096 + 8 * 256 + 16 + 8 * 256 + 2 * 2048 + 19,
            "unexpected number of distinct words: " + std::to_string(produced.size()));
    // Two-word instructions: the first word's opcode bits and the second word's 1111 prefix.
    check("goto 0xABCDE\ncall 0x12345, fast\nmovff 0xFD8, 0x123\nlfsr 2, 0xABC\n",
          {0xEFDE, 0xFABC, 0xED45, 0xF123, 0xCFD8, 0xF123, 0xEE2A, 0xF0BC}, "two-word", /*distinct=*/false);
    std::cout << "PASS opcode space (" << produced.size() << " distinct one-word encodings)\n";
}

// An error inside an asm block names the C source line (from `__asmline`) and the statement's text.
void testAsmLineNumbers() {
    expectError([] { rcc::assemblePIC18("__asmline 40\nnop\nmovlw 300\n__asmline 0\n"); },
                "line 41: asm { ... }: 'movlw': literal 300 doesn't fit in a byte (-128 to 255) in 'movlw 300'",
                "asm line number");
    expectError([] { rcc::assemblePIC18("__asmline 7\nfoo 1\n__asmline 0\n"); },
                "line 7: asm { ... }: unsupported instruction 'foo' in 'foo 1'", "asm line number, unknown mnemonic");
    std::cout << "PASS asm line numbers\n";
}

// Under separate compilation, a constant operand gets the same range checks as in a whole program;
// a label of this object or an external symbol gets a relocation instead.
void testObjectMode() {
    expectError([] { rcc::assemblePIC18Object("movlw 300\n"); }, "literal 300 doesn't fit", "object movlw 300");
    expectError([] { rcc::assemblePIC18Object("movwf 0x1000\n"); }, "outside the 12-bit data space", "object movwf");
    expectError([] { rcc::assemblePIC18Object("goto 0x100000\n"); }, "beyond the 20-bit", "object goto");
    expectError([] { rcc::assemblePIC18Object("bra ext\n"); }, "can't reach the external symbol 'ext'", "object bra ext");
    expectError([] { rcc::assemblePIC18Object("here: nop\nmovwf here\n"); }, "a code label isn't a data-memory address",
                "object movwf code label");

    rcc::ObjectFile obj = rcc::assemblePIC18Object("movlw ext\nmovwf ext\ngoto efn\nmovff ext, ext2\n");
    require(obj.relocations.size() == 1 + 1 + 3 + 2, "object: external operands should each get their relocations");
    require(obj.relocations[0].offset == 0 && obj.relocations[0].type == rcc::kPIC18RelocDataAbs8,
            "object: movlw ext should be a data relocation at byte 0");
    require(obj.relocations[5].offset == 8 && obj.relocations[6].offset == 10,
            "object: movff's two relocations should land on its two words' low bytes");

    // A data label of this object, loaded as a literal (taking a global's address), is relocated.
    obj = rcc::assemblePIC18Object("movlw g_x\norgram 0\ng_x: res 2\n");
    require(obj.relocations.size() == 1 && obj.relocations[0].symbolName == "..d" &&
                obj.relocations[0].type == rcc::kPIC18RelocDataAbs8,
            "object: movlw of a local data label should be relocated against ..d");

    // A code label of this object, taken with movlwcl/movlwch, is relocated against itself with a 0 field.
    obj = rcc::assemblePIC18Object("nop\nfn_f: nop\nmovlwcl fn_f\nmovlwch fn_f\n");
    require(obj.relocations.size() == 2 && obj.relocations[0].symbolName == "fn_f" &&
                obj.relocations[0].type == rcc::kPIC18RelocCodeLo && obj.relocations[1].type == rcc::kPIC18RelocCodeHi,
            "object: movlwcl/movlwch of a local code label should be relocated against the label");
    require(obj.textBytes[4] == 0 && obj.textBytes[6] == 0, "object: movlwcl/movlwch field should be 0 before linking");

    // A relative branch within the object needs no relocation.
    obj = rcc::assemblePIC18Object("top: nop\nbra top\n");
    require(obj.relocations.empty() && obj.textBytes[2] == 0xFE && obj.textBytes[3] == 0xD7,
            "object: bra to a local label should be position-independent");
    std::cout << "PASS object mode\n";
}

// `org` places the following words at its address, filling the gap with the erased value 0xFFFF.
void testOrg() {
    std::vector<uint16_t> got = words(rcc::assemblePIC18("goto there\norg 0x10\nthere: nop\n"));
    require(got.size() == 17 && got[0] == 0xEF10 && got[1] == 0xF000 && got[16] == 0x0000,
            "org 0x10: code not placed at word 0x10");
    for (size_t i = 2; i < 16; i++) require(got[i] == 0xFFFF, "org 0x10: gap not filled with 0xFFFF");
    expectError([] { rcc::assemblePIC18("nop\nnop\norg 1\nnop\n"); }, "'org' moved the code address back", "org back");
    std::cout << "PASS org\n";
}

// A whole program fills at most the PIC18F2420's 8192 words of program memory.
void testProgramMemorySize() {
    std::string text;
    for (int i = 0; i < 8192; i++) text += "nop\n";
    require(words(rcc::assemblePIC18(text)).size() == 8192, "8192 words should fit");
    expectError([&] { rcc::assemblePIC18(text + "nop\n"); },
                "program memory exhausted: the program needs 8193 words, and the PIC18F2420 has 8192", "8193 words");
    expectError([] { rcc::assemblePIC18("org 0x1fff\ngoto 0\n"); }, "program memory exhausted", "org past the end");
    std::cout << "PASS program memory size\n";
}

// Whole-program data lives in the 128-byte Access RAM.
void testDataSize() {
    rcc::assemblePIC18("orgram 0\nall: res 128\n");
    expectError([] { rcc::assemblePIC18("orgram 0\nall: res 129\n"); }, "Access Bank GPR space exhausted", "129 bytes");
    std::cout << "PASS data memory size\n";
}

}  // namespace

int main() {
    try {
        testManifest("tests/isa/pic18.txt");
        testOpcodeSpace();
        testAsmLineNumbers();
        testObjectMode();
        testOrg();
        testProgramMemorySize();
        testDataSize();
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
    return 0;
}
