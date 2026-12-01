#include "codegen/stm8/STM8Assembler.h"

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

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (unsigned char b : bytes) o << std::hex << (b < 16 ? "0" : "") << static_cast<int>(b) << " ";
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

void expectBytes(const std::string &asmText, const std::vector<uint8_t> &want, const std::string &label) {
    std::string got = rcc::assembleSTM8(asmText);
    std::string w(want.begin(), want.end());
    require(got == w, label + ": got " + hex(got) + "expected " + hex(w));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleSTM8(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but '" + asmText + "' assembled");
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

// Every entry of tests/isa/stm8.txt: `mnemonic | mode | variant | example lines... | bytes`, where
// an example line starting `L:` defines a label and a reserved entry's last field is
// `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 5, "malformed manifest line: " + raw);
        std::string asmText;
        for (size_t i = 3; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        std::string label = "manifest '" + trim(raw).substr(0, 160) + "'";
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.substr(7), label); });
            rejected++;
            continue;
        }
        std::vector<uint8_t> bytes;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) bytes.push_back(static_cast<uint8_t>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectBytes(asmText, bytes, label); });
        checked++;
    }
    require(checked > 650, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 35, "manifest had only " + std::to_string(rejected) + " reserved entries");
    return checked;
}

const rcc::ObjSymbol *findSymbol(const rcc::ObjectFile &obj, const std::string &name) {
    for (const auto &s : obj.symbols) {
        if (s.name == name) return &s;
    }
    return nullptr;
}

void testObjectRelocations() {
    // Code labels relocate against "..", RAM labels against "..d", undefined names against
    // themselves, and extended addresses use the 24-bit kind.
    rcc::ObjectFile obj = rcc::assembleSTM8Object(
        "org 0\n"
        "start: ldw x,#here\n"
        "here: ld a,cell\n"
        "call ext\n"
        "int start\n"
        "cell: ram 2\n"
        "other: ram 1\n");
    require(obj.textBytes.size() == 3 + 3 + 3 + 4, "object: wrong text size");
    require(obj.dataSize == 3, "object: RAM reservation should total 3 bytes");
    require(obj.relocations.size() == 4, "object: expected 4 relocations");
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == ".." &&
                obj.relocations[0].type == rcc::kSTM8RelocAbs16,
            "object: ldw x,#here should relocate against '..'");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..d",
            "object: ld a,cell should relocate against '..d'");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "ext",
            "object: call ext should relocate against 'ext'");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].type == rcc::kSTM8RelocAbs24,
            "object: int start should use the 24-bit relocation");
    const rcc::ObjSymbol *other = findSymbol(obj, "other");
    require(other && other->isData && other->value == 2, "object: 'other' should be RAM offset 2");
    const rcc::ObjSymbol *ext = findSymbol(obj, "ext");
    require(ext && !ext->isDefined, "object: 'ext' should be an undefined symbol");

    std::vector<uint8_t> image = {0x82, 0x00, 0x80, 0x10};
    rcc::patchSTM8Abs24(image, 1, 0x018000, 0);
    require(image[1] == 0x02 && image[2] == 0x00 && image[3] == 0x10, "patchSTM8Abs24 should add into all 3 bytes");
}

void testObjectRestrictions() {
    auto expectObjError = [](const std::string &text, const std::string &needle, const std::string &label) {
        try {
            rcc::assembleSTM8Object(text);
        } catch (const std::runtime_error &e) {
            require(std::string(e.what()).find(needle) != std::string::npos,
                    label + ": error '" + e.what() + "' doesn't mention '" + needle + "'");
            return;
        }
        throw std::runtime_error(label + ": expected an error");
    };
    expectObjError("jra far_away\n", "must be defined in this file", "object: relative branch to an external label");
    expectObjError("ld a,#label\nlabel: nop\n", "can't fit an 8-bit field", "object: relocatable byte immediate");
    expectObjError("cell: ram 1\njra cell\n", "is a RAM address", "object: branch to RAM");
}

void testRawLimits() {
    expectError("org $8000\nbig: ram 4097\n", "bytes of RAM", "raw: too much RAM");
    std::string tooBig = "org $FFFE\nnop\nnop\nnop\n";
    expectError(tooBig, "past the 0x10000 limit", "raw: code past 64K");
    expectBytes("org $FFFE\nnop\nnop\n", {0x9D, 0x9D}, "raw: code up to the 64K limit");
}

void testSourceLines() {
    // `__asmline N` maps the following lines to C source lines N, N+1, ...
    expectError("nop\n__asmline 40\nnop\nfrob a\n__asmline 0\n", "line 41: asm { ... }: unknown instruction 'frob'",
                "asmline: error reported on the mapped C line");
    expectError("__asmline 7\nld a,#300\n", "line 7: asm { ... }: value '#300' (300) is out of range -128..255 in 'ld a,#300'",
                "asmline: range error names the operand and the line");
}

void testCaseAndNumbers() {
    expectBytes("LD A,#$5A\nld a,#0x5a\nld a,#%01011010\nld a,#90\nld a,#'Z'\n",
                {0xA6, 0x5A, 0xA6, 0x5A, 0xA6, 0x5A, 0xA6, 0x5A, 0xA6, 0x5A}, "numbers: hex/binary/decimal/char forms");
    expectBytes("ldw x,#-1\nld a,#-128\n", {0xAE, 0xFF, 0xFF, 0xA6, 0x80}, "numbers: negative immediates");
    expectBytes("ld a,($10+2,x)\nld a,(($10+2),x)\n", {0xE6, 0x12, 0xE6, 0x12}, "numbers: offset expressions");
    expectBytes("ld a,($100-1)\n", {0xB6, 0xFF}, "numbers: a parenthesized direct address");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/stm8.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        collect(testObjectRelocations);
        collect(testObjectRestrictions);
        collect(testRawLimits);
        collect(testSourceLines);
        collect(testCaseAndNumbers);
        if (!failures.empty()) {
            std::cerr << failures.size() << " stm8 assembler checks failed:\n";
            for (const auto &f : failures) std::cerr << "  " << f << "\n";
            return 1;
        }
        std::cout << "stm8_assembler_test: " << checked << " manifest encodings and " << rejected
                  << " rejected forms OK\n";
    } catch (const std::exception &e) {
        std::cerr << "stm8_assembler_test: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
