#include "codegen/avr/AVRAssembler.h"

#include <cstdint>
#include <functional>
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

std::string words(const std::vector<uint16_t> &ws) {
    std::string s;
    for (uint16_t w : ws) {
        s.push_back(static_cast<char>(w & 0xFF));
        s.push_back(static_cast<char>(w >> 8));
    }
    return s;
}

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        uint32_t w = static_cast<uint8_t>(bytes[i]) | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[i + 1])) << 8);
        o << std::hex << "0x" << w << " ";
    }
    return o.str();
}

std::vector<std::string> failures;

// Records a manifest mismatch instead of stopping, so one run reports every failing entry.
void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
}

void expectWords(const std::string &asmText, const std::vector<uint16_t> &ws, const std::string &label) {
    std::string got = rcc::assembleAVR(asmText);
    require(got == words(ws), label + ": got " + hex(got) + "expected " + hex(words(ws)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleAVR(asmText);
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

// Every entry of tests/isa/avr.txt: `mnemonic | form | extension | real syntax | example... |
// words`, where the example's own lines are separated by " | " and a rejected entry's last field
// is `REJECT <error text>`.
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
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.substr(7), label); });
            rejected++;
            continue;
        }
        std::vector<uint16_t> ws;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) ws.push_back(static_cast<uint16_t>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectWords(asmText, ws, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked > 550, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 90, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testCodegenSequences() {
    // AVRCodegen.cpp's entry sequence, frame access and wide-value byte loops.
    expectWords("eor r23, r23\nldi r16, 255\nout 0x3d, r16\nldi r16, 8\nout 0x3e, r16\n",
                {0x2777, 0xEF0F, 0xBF0D, 0xE008, 0xBF0E}, "entry sequence");
    expectWords("ldd r20, 5(r28)\nstd 5(r28), r20\nld r20, ai (r30)\nst ai (r26), r20\n",
                {0x814D, 0x834D, 0x9141, 0x934D}, "frame and pointer access");
    expectWords("push r28\npush r29\nin r28, 0x3d\nin r29, 0x3e\nmovw r30, r28\npop r29\npop r28\nret\n",
                {0x93CF, 0x93DF, 0xB7CD, 0xB7DE, 0x01FE, 0x91DF, 0x91CF, 0x9508}, "prologue/epilogue");
    expectWords("mul r16, r18\nmov r22, r0\nadd r16, r18\nadc r17, r19\nlsr r31\nror r30\nicall\n",
                {0x9F02, 0x2D60, 0x0F02, 0x1F13, 0x95F6, 0x95E7, 0x9509}, "multiply, add and indirect call");
}

void testLabelOperands() {
    expectWords("g: ram 2\nlds r16, g\nsts g+1, r17\n", {0x9100, 0x0100, 0x9310, 0x0101}, "ram label is an SRAM address");
    expectWords("ldiw r26, g\ng: ram 2\n", {0xE0A0, 0xE0B1}, "ldiw of a forward ram label");
    expectWords("nop\nf: ret\nldiwc r30, f\n", {0x0000, 0x9508, 0xE0E2, 0xE0F0}, "ldiwc is a flash byte address");
    expectWords("k = 0x3f\nin r0, k\nldi r16, k\nadiw r24, k\n", {0xB60F, 0xE30F, 0x96CF}, "equate as immediate");
    expectWords("ldd r0, q(r28)\nq = 7\n", {0x800F}, "forward equate as displacement");
    expectWords("L: brne L\nrjmp L\ncall L\n", {0xF7F9, 0xCFFE, 0x940E, 0x0000}, "backward label targets");
    expectWords("org 0x100\njmp L\nL: ret\n", {0x940C, 0x0082, 0x9508}, "org shifts jmp's word address");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleAVRObject("call ext\njmp local\nlds r0, g\nlocal: ret\ng: ram 1\n");
    require(obj.relocations.size() == 3, "expected three relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kAVRRelocCallWord && obj.relocations[0].offset == 2 &&
                obj.relocations[0].symbolName == "ext",
            "call ext relocation");
    require(obj.relocations[1].type == rcc::kAVRRelocCallWord && obj.relocations[1].offset == 6 &&
                obj.relocations[1].symbolName == "..",
            "jmp local relocation");
    require(obj.relocations[2].type == rcc::kAVRRelocAbs16 && obj.relocations[2].offset == 10 &&
                obj.relocations[2].symbolName == "..d",
            "lds relocation");
    require(obj.textBytes.size() == 14, "object text size " + std::to_string(obj.textBytes.size()));
    bool threw = false;
    try {
        rcc::assembleAVRObject("rjmp ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("target 'ext' isn't defined in this file") != std::string::npos;
    }
    require(threw, "a relative jump to an external symbol must be rejected");
}

void testRejections() {
    expectError("frob r0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("breq L\nnop\n", "undefined symbol 'L'", "undefined label");
    expectError("ld r0, [r26]\n", "bracketed operands", "bracketed operand");
    expectError("times (2) nop\n", "'times' isn't part of this target's dialect", "times");
    expectError("ldiw r15, g\ng: ram 2\n", "register must be r16-r30", "ldiw low register");
    expectError("lds r0, nowhere\n", "has no SRAM address", "lds of a non-ram label");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    andi r5, 1\n__asmline 0\n",
                "line 42: asm { ... }: 'andi': register must be r16-r31, not 'r5' in 'andi r5, 1'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nld r0, (r27)\n__asmline 0\n",
                "line 8: asm { ... }: only X (r26), Y (r28) or Z (r30) can be used for indirect addressing in "
                "'ld r0, (r27)'",
                "operand error inside a mapped asm block");
    expectError("__asmline 7\n\nldi r16, ]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("__asmline 3\nbreq L\norg 0x1000\nL: nop\n__asmline 0\n",
                "line 3: asm { ... }: 'breq': target out of range (-64..63 words) in 'breq L'",
                "pass-two error inside a mapped asm block");
    try {
        rcc::assembleAVR("__asmline 7\nnop\n__asmline 0\nfrob r1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/avr.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testLabelOperands();
        testObjectRelocations();
        testRejections();
        testAsmLineMapping();
        std::cout << "avr_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "avr_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
