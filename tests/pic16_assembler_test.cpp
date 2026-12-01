#include "codegen/pic16/PIC16Assembler.h"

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

void expectWord(const std::string &asmText, uint16_t want, const std::string &label) {
    std::vector<uint16_t> got = words(rcc::assemblePIC16(asmText));
    require(got.size() == 1 && got[0] == want,
            label + ": got " + (got.empty() ? std::string("nothing") : hex(got[0])) + ", expected " + hex(want));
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

// Every entry of tests/isa/pic16.txt: `mnemonic | form | variant | real syntax | example | word`, where a rejected
// entry's last field is `REJECT <error text>`.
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
        std::string asmText = trim(parts[4]) + "\n";
        std::string last = trim(parts[5]);
        std::string label = "manifest '" + trim(raw) + "'";
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError([&] { rcc::assemblePIC16(asmText); }, last.substr(7), label); });
            rejected++;
            continue;
        }
        mnemonics.insert(trim(parts[0]));
        collect([&] { expectWord(asmText, static_cast<uint16_t>(std::stoul(last, nullptr, 16)), label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(mnemonics.size() == 37, "manifest covers " + std::to_string(mnemonics.size()) + " mnemonics, not 37");
    require(checked >= 200, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 50, "manifest had only " + std::to_string(rejected) + " rejected entries");
    std::cout << "PASS manifest (" << checked << " encodings, " << rejected << " rejections)\n";
}

// Assembles every operand value of every mnemonic and checks each word against the manual's bit
// fields, and that no two (mnemonic, operands) pairs share a word.
void testOpcodeSpace() {
    std::set<uint16_t> produced;
    auto check = [&](const std::string &text, const std::vector<uint16_t> &want, const std::string &what) {
        std::vector<uint16_t> got = words(rcc::assemblePIC16(text));
        require(got == want, what + ": encodings differ from the manual's bit fields");
        for (uint16_t w : got) {
            require(w <= 0x3FFF, what + ": word " + hex(w) + " is wider than 14 bits");
            require(produced.insert(w).second, what + ": word " + hex(w) + " is produced twice");
        }
    };
    const std::pair<const char *, uint16_t> fd[] = {
        {"addwf", 0x7}, {"andwf", 0x5}, {"comf", 0x9}, {"decf", 0x3},  {"decfsz", 0xB}, {"incf", 0xA}, {"incfsz", 0xF},
        {"iorwf", 0x4}, {"movf", 0x8},  {"rlf", 0xD},  {"rrf", 0xC},   {"subwf", 0x2},  {"swapf", 0xE}, {"xorwf", 0x6},
    };
    for (const auto &[m, op] : fd) {
        std::string text;
        std::vector<uint16_t> want;
        for (int d = 0; d < 2; d++) {
            for (int f = 0; f < 128; f++) {
                text += std::string(m) + " " + std::to_string(f) + ", " + (d ? "f" : "w") + "\n";
                want.push_back(static_cast<uint16_t>((op << 8) | (d << 7) | f));
            }
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> f1[] = {{"movwf", 0x0080}, {"clrf", 0x0180}};
    for (const auto &[m, base] : f1) {
        std::string text;
        std::vector<uint16_t> want;
        for (int f = 0; f < 128; f++) {
            text += std::string(m) + " " + std::to_string(f) + "\n";
            want.push_back(static_cast<uint16_t>(base | f));
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> fb[] = {{"bcf", 0}, {"bsf", 1}, {"btfsc", 2}, {"btfss", 3}};
    for (const auto &[m, op] : fb) {
        std::string text;
        std::vector<uint16_t> want;
        for (int b = 0; b < 8; b++) {
            for (int f = 0; f < 128; f++) {
                text += std::string(m) + " " + std::to_string(f) + ", " + std::to_string(b) + "\n";
                want.push_back(static_cast<uint16_t>(0x1000 | (op << 10) | (b << 7) | f));
            }
        }
        check(text, want, m);
    }
    const std::pair<const char *, uint16_t> lit[] = {{"movlw", 0x30}, {"retlw", 0x34}, {"iorlw", 0x38}, {"andlw", 0x39},
                                                     {"xorlw", 0x3A}, {"sublw", 0x3C}, {"addlw", 0x3E}};
    for (const auto &[m, op] : lit) {
        std::string text;
        std::vector<uint16_t> want;
        for (int k = 0; k < 256; k++) {
            text += std::string(m) + " " + std::to_string(k) + "\n";
            want.push_back(static_cast<uint16_t>((op << 8) | k));
        }
        check(text, want, m);
    }
    // In two halves: one image holds at most the PIC16F84A's 1024 words.
    for (const auto &[m, op] : {std::pair<const char *, uint16_t>{"call", 0x2000}, {"goto", 0x2800}}) {
        for (int half = 0; half < 2; half++) {
            std::string text;
            std::vector<uint16_t> want;
            for (int k = half * 1024; k < (half + 1) * 1024; k++) {
                text += std::string(m) + " " + std::to_string(k) + "\n";
                want.push_back(static_cast<uint16_t>(op | k));
            }
            check(text, want, m);
        }
    }
    check("nop\nreturn\nretfie\noption\nsleep\nclrwdt\nclrw\ntris 5\ntris 6\ntris 7\n",
          {0x0000, 0x0008, 0x0009, 0x0062, 0x0063, 0x0064, 0x0100, 0x0065, 0x0066, 0x0067}, "implied/tris");
    require(produced.size() == 14 * 256 + 2 * 128 + 4 * 1024 + 7 * 256 + 2 * 2048 + 10,
            "unexpected number of distinct words: " + std::to_string(produced.size()));
    std::cout << "PASS opcode space (" << produced.size() << " distinct words)\n";
}

// An error inside an asm block names the C source line (from `__asmline`) and the statement's text.
void testAsmLineNumbers() {
    expectError([] { rcc::assemblePIC16("__asmline 40\nnop\nmovlw 300\n__asmline 0\n"); },
                "line 41: asm { ... }: 'movlw': literal 300 doesn't fit in a byte (-128 to 255) in 'movlw 300'",
                "asm line number");
    expectError([] { rcc::assemblePIC16("__asmline 7\nfoo 1\n__asmline 0\n"); },
                "line 7: asm { ... }: unsupported instruction 'foo' in 'foo 1'", "asm line number, unknown mnemonic");
    std::cout << "PASS asm line numbers\n";
}

// Under separate compilation, a constant operand gets the same range checks as in a whole
// program: only a relocated (label/external) operand skips them.
void testObjectModeRangeChecks() {
    expectError([] { rcc::assemblePIC16Object("movlw 300\n"); }, "literal 300 doesn't fit", "object movlw 300");
    expectError([] { rcc::assemblePIC16Object("movwf 0x80\n"); }, "file address 128 doesn't fit", "object movwf 0x80");
    expectError([] { rcc::assemblePIC16Object("goto 0x800\n"); }, "address 2048 is beyond", "object goto 0x800");
    rcc::ObjectFile obj = rcc::assemblePIC16Object("movlw ext\nmovwf ext\ngoto efn\n");
    require(obj.relocations.size() == 3, "object: external operands should each get one relocation");
    std::cout << "PASS object-mode range checks\n";
}

// `org` places the following words at its address, filling the gap with the erased value 0x3FFF.
void testOrg() {
    std::vector<uint16_t> got = words(rcc::assemblePIC16("goto there\norg 0x10\nthere: nop\n"));
    require(got.size() == 17 && got[0] == 0x2810 && got[16] == 0x0000, "org 0x10: code not placed at word 0x10");
    for (size_t i = 1; i < 16; i++) require(got[i] == 0x3FFF, "org 0x10: gap not filled with 0x3FFF");
    expectError([] { rcc::assemblePIC16("nop\nnop\norg 1\nnop\n"); }, "'org' moved the code address back", "org back");
    std::cout << "PASS org\n";
}

// A whole program fills at most the PIC16F84A's 1024 words of program memory.
void testProgramMemorySize() {
    std::string text;
    for (int i = 0; i < 1024; i++) text += "nop\n";
    require(words(rcc::assemblePIC16(text)).size() == 1024, "1024 words should fit");
    expectError([&] { rcc::assemblePIC16(text + "nop\n"); },
                "program memory exhausted: the program needs 1025 words, and the PIC16F84A has 1024", "1025 words");
    expectError([] { rcc::assemblePIC16("org 0x3ff\nnop\nnop\n"); }, "program memory exhausted", "org past the end");
    std::cout << "PASS program memory size\n";
}

}  // namespace

int main() {
    try {
        testManifest("tests/isa/pic16.txt");
        testOpcodeSpace();
        testAsmLineNumbers();
        testObjectModeRangeChecks();
        testProgramMemorySize();
        testOrg();
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
    return 0;
}
