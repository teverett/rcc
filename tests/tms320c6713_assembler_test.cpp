#include "codegen/tms320c6713/Tms320C6713Assembler.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::string words(const std::vector<uint32_t> &ws) {
    std::string s;
    for (uint32_t w : ws) {
        for (int i = 0; i < 4; i++) s.push_back(static_cast<char>((w >> (8 * i)) & 0xFF));
    }
    return s;
}

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (size_t i = 0; i + 3 < bytes.size(); i += 4) {
        uint32_t w = 0;
        for (int b = 3; b >= 0; b--) w = (w << 8) | static_cast<uint8_t>(bytes[i + static_cast<size_t>(b)]);
        o << std::hex << "0x" << w << " ";
    }
    return o.str();
}

void expectBytes(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = rcc::assembleTms320C6713(asmText);
    require(got == want, label + ": got " + hex(got) + "expected " + hex(want));
}

void expectWords(const std::string &asmText, const std::vector<uint32_t> &ws, const std::string &label) {
    expectBytes(asmText, words(ws), label);
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleTms320C6713(asmText);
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

// Every entry of tests/isa/tms320c6713.txt: `mnemonic | form | unit | example | words`, where
// the example's own lines are separated by " | ", or `... | REJECT <error text>`.
std::pair<int, int> testManifest(const std::string &path) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int accepted = 0;
    int rejected = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 5, "malformed manifest line: " + raw);
        std::string asmText;
        for (size_t i = 3; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        if (last.rfind("REJECT ", 0) == 0) {
            expectError(asmText, last.substr(7), "manifest '" + trim(raw) + "'");
            rejected++;
            continue;
        }
        std::istringstream wordStream(last);
        std::string tok;
        std::string want;
        while (wordStream >> tok) {
            uint32_t w = static_cast<uint32_t>(std::stoul(tok, nullptr, 16));
            want += words({w});
        }
        std::string got = rcc::assembleTms320C6713(asmText);
        // Data examples (db/dh) can end part-way through a word; the manifest pads that word
        // with zero bytes.
        require(got.size() <= want.size() && got == want.substr(0, got.size()) &&
                    want.substr(got.size()).find_first_not_of('\0') == std::string::npos,
                "manifest '" + trim(raw) + "': got " + hex(got + std::string((4 - got.size() % 4) % 4, '\0')) +
                    "expected " + hex(want));
        accepted++;
    }
    require(accepted > 1000, "manifest had only " + std::to_string(accepted) + " encodings");
    require(rejected > 90, "manifest had only " + std::to_string(rejected) + " rejections");
    return {accepted, rejected};
}

void testCodegenSequences() {
    // The entry stub, a frame push, a load with its delay slots, and the return Tms320C6713Codegen
    // emits.
    expectWords("mvk 0,b13\nmvkl 1048576,b15\nmvkh 1048576,b15\n", {0x0680002Au, 0x0780002Au, 0x0780086Au},
                "entry stub");
    expectWords("mvk -4,b11\nadd b15,b11,b15\nstw b14,*b15\n", {0x05FFFE2Au, 0x07ADE07Au, 0x073C02F6u}, "push");
    expectWords("ldw *b2,b0\nnop\nnop\nnop\nnop\n", {0x000802E6u, 0, 0, 0, 0}, "load and its delay slots");
    expectWords("b b3\n", {0x000C0362u}, "return through B3");
    expectWords("[!b0] b L\n[b0] b L\nL:\n", {0x30000112u, 0x20000112u}, "conditional branches on B0");
}

// cst21 is relative to the branch's fetch packet (its address with the low 5 bits cleared),
// not to the branch itself.
void testBranchDisplacement() {
    expectWords("nop\nnop\nnop\nb L\nL:\n", {0, 0, 0, 0x00000212u}, "branch in the middle of a fetch packet");
    expectWords("nop\nnop\nnop\nnop\nnop\nnop\nnop\nb L\nL:\n", {0, 0, 0, 0, 0, 0, 0, 0x00000412u},
                "branch in the last slot of a fetch packet");
    expectWords("L:\nnop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\nnop\nb L\n", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0FFFFC12u},
                "backward branch from the second fetch packet");
    expectWords("halt:\nb halt\n", {0x00000012u}, "self-loop at a fetch-packet start");
    expectWords("nop\nhalt:\nb halt\n", {0, 0x00000092u}, "self-loop mid-packet still targets PCE1 + 4");
    expectError("b L\norg 0x400000\nL:\n", "21-bit range", "branch beyond the 21-bit range");
    expectError("b 2\n", "4-byte boundary", "branch to an odd address");
}

void testLabelHalves() {
    expectWords("org 0x12345670\nmvkl L,b3\nmvkh L,b3\nL:\n", {0x01AB3C2Au, 0x01891A6Au}, "label halves");
    expectWords("mvkl 0x8000,b3\nmvkh 0x8000,b3\n", {0x01C0002Au, 0x0180006Au}, "MVKH takes the high half");
    expectWords("mvklh 0x8000,b3\n", {0x01C0006Au}, "MVKLH takes a 16-bit constant");
    expectError("mvk L,b3\norg 0x10000\nL:\n", "MVK's signed 16-bit range", "MVK of a label above 32767");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob b1\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob b1'", "error inside a mapped asm block");
    expectError("__asmline 7\nadd .L2 16,b4,b3\n__asmline 0\n", "line 7: asm { ... }: constant 16 is out of range",
                "range error inside a mapped asm block");
    try {
        rcc::assembleTms320C6713("__asmline 7\nnop\n__asmline 0\nfrob b1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
    expectError("__asmline 9\n|| nop\n__asmline 0\n", "line 9: asm { ... }: parallel execute packets",
                "parallel bar inside a mapped asm block");
}

void testDataAndAlignment() {
    expectBytes("db 1,2\ndh 0x1234\n", std::string("\x01\x02\x34\x12", 4), "db/dh");
    expectError("db 1\nnop\n", "4-byte boundary", "instruction after an odd number of data bytes");
    expectError("x = 1\nx = 2\n", "defined more than once", "equate defined twice");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/tms320c6713.txt";
    try {
        auto [accepted, rejected] = testManifest(manifest);
        testCodegenSequences();
        testBranchDisplacement();
        testLabelHalves();
        testAsmLineMapping();
        testDataAndAlignment();
        std::cout << "tms320c6713_assembler_test: all checks passed (" << accepted << " encodings, " << rejected
                  << " rejections)\n";
    } catch (const std::exception &e) {
        std::cerr << "tms320c6713_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
