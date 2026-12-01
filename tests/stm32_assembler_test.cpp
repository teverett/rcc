#include "codegen/stm32/STM32Assembler.h"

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

std::string halfwords(const std::vector<uint16_t> &hs) {
    std::string s;
    for (uint16_t h : hs) {
        s.push_back(static_cast<char>(h & 0xFF));
        s.push_back(static_cast<char>(h >> 8));
    }
    return s;
}

std::string hex(const std::string &bytes) {
    std::ostringstream o;
    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        uint32_t h = static_cast<uint8_t>(bytes[i]) | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[i + 1])) << 8);
        o << std::hex << "0x" << h << " ";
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

void expectHalfwords(const std::string &asmText, const std::vector<uint16_t> &hs, const std::string &label) {
    std::string got = rcc::assembleSTM32(asmText);
    require(got == halfwords(hs), label + ": got " + hex(got) + "expected " + hex(halfwords(hs)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleSTM32(asmText);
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

// Every entry of tests/isa/stm32.txt: `mnemonic | form | extension | UAL | example... | halfwords`,
// where the example's own lines are separated by " | " and a reserved entry's last field is
// `REJECT <error text>`.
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
        std::string label = "manifest '" + trim(raw).substr(0, 200) + "'";
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.substr(7), label); });
            rejected++;
            continue;
        }
        std::vector<uint16_t> hs;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) hs.push_back(static_cast<uint16_t>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectHalfwords(asmText, hs, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked > 760, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 90, "manifest had only " + std::to_string(rejected) + " reserved entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue, frame access and call/return sequence STM32Codegen.cpp emits.
    expectHalfwords("push lr\npush r7\nmov r7,sp\nsub sp,sp,8\nmov sp,r7\npop r7\npop pc\n",
                    {0xB500, 0xB480, 0x466F, 0xB082, 0x46BD, 0xBC80, 0xBD00}, "prologue/epilogue");
    expectHalfwords("subw sp,sp,600\naddw sp,sp,600\nadd sp,sp,8\n", {0xF2AD, 0x2D58, 0xF20D, 0x2D58, 0xB002},
                    "large frame and argument release");
    expectHalfwords("movw r0,5\nmovw r1,0xffff\nmovt r1,0xffff\nadds r2,r2,r3\nsubs r2,r2,r3\nmuls r0,r1,r0\n",
                    {0xF240, 0x0005, 0xF64F, 0x71FF, 0xF6CF, 0x71FF, 0x18D2, 0x1AD2, 0x4348}, "constants and arithmetic");
    expectHalfwords("lsls r0,r0,r3\nlsrs r6,r6,r3\nasrs r1,r1,r3\ncmp r0,0\nsdiv r2,r1,r0\nudiv r4,r0,r1\n",
                    {0x4098, 0x40DE, 0x4119, 0x2800, 0xFB91, 0xF2F0, 0xFBB0, 0xF4F1}, "shifts, compare, divide");
    expectHalfwords("ldrsb r0,[r2]\nldrsh r0,[r2]\nldrb r0,[r2]\nldrh r0,[r2]\nsxtb r0,r0\nuxth r0,r0\n",
                    {0xF992, 0x0000, 0xF9B2, 0x0000, 0x7810, 0x8810, 0xB240, 0xB280}, "narrow loads and extends");
    expectHalfwords("adcs r1,r5\nsbcs r1,r5\nnegs r0,r0\nmvns r0,r0\norrs r0,r1\nands r4,r5\neors r3,r2\n",
                    {0x4169, 0x41A9, 0x4240, 0x43C0, 0x4308, 0x402C, 0x4053}, "flag-setting ALU forms");
    expectHalfwords("L: cmp r0,r1\nbeq L\nblx r0\nb L\n", {0x4288, 0xD0FD, 0x4780, 0xE7FB}, "compare and branch");
    // SRAM clear in the reset handler.
    expectHalfwords("movs r2,0\nL: str r2,[r0],4\ncmp r0,r1\nblo L\n", {0x2200, 0xF840, 0x2B04, 0x4288, 0xD3FB},
                    "startup clear loop");
}

void testMemoryLayout() {
    // A whole program: flash at 0x08000000 with the reset vector table, RAM labels at 0x20000000.
    std::string text =
        "org 0x08000000\ndw 0x20002000\ndw start+1\nstart:\nmovw r2,g\nmovt r2,g\nldr r0,[r2]\nhalt: b halt\n"
        "ramorg 0x20000000\npad: ram 3\nram 1\ng: ram 4\n";
    expectHalfwords(text,
                    {0x2000, 0x2000, 0x0009, 0x0800, 0xF240, 0x0204, 0xF2C2, 0x0200, 0x6810, 0xE7FE},
                    "vector table, flash code and RAM labels");
    std::string got = rcc::assembleSTM32("nop\nramorg 0x20000000\nbig: ram 4096\n");
    require(got.size() == 2, "a RAM reservation adds no image bytes, got " + std::to_string(got.size()));
    expectError("ramorg 0x20000000\nadds r0,r0,r1\n", "can't appear after 'ramorg'", "instruction in RAM");
    expectError("ramorg 0x20000000\nx: ram 4\nb x\n", "can't appear after 'ramorg'", "branch placed in RAM");
    expectError("b x\nramorg 0x20000000\nx: ram 4\n", "is a RAM address, not code in flash", "branch to RAM");
    expectError("ram 4\n", "only follows 'ramorg'", "ram in flash");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleSTM32Object(
        "org 0\nf:\nmovw r0,ext\nmovt r0,ext\nbl fn\nmovw r1,v+4\nmovt r1,v+4\nmovw r2,f\nmovt r2,f\ndw f+1\n"
        "ramorg 0\nu: ram 2\nram 2\nv: ram 8\n");
    const auto &r = obj.relocations;
    require(r.size() == 8, "expected eight relocations, got " + std::to_string(r.size()));
    require(r[0].type == rcc::kSTM32RelocMovWLo && r[0].offset == 0 && r[0].symbolName == "ext", "movw ext");
    require(r[1].type == rcc::kSTM32RelocMovTHi && r[1].offset == 4 && r[1].symbolName == "ext", "movt ext");
    require(r[2].type == rcc::kSTM32RelocBranch25 && r[2].offset == 8 && r[2].symbolName == "fn", "bl fn");
    require(r[3].type == rcc::kSTM32RelocMovWLo && r[3].offset == 12 && r[3].symbolName == "..d", "movw RAM label");
    require(r[4].type == rcc::kSTM32RelocMovTHi && r[4].offset == 16 && r[4].symbolName == "..d", "movt RAM label");
    require(r[5].symbolName == ".." && r[5].offset == 20, "movw flash label");
    require(r[6].symbolName == ".." && r[6].offset == 24, "movt flash label");
    require(r[7].type == rcc::kSTM32RelocAbs32 && r[7].symbolName == ".." && r[7].offset == 28, "dw flash label");
    // The embedded RAM offset (v+4 = 8) is relative to this object's RAM, which the linker adds.
    require(obj.textBytes[12 + 2] == 8, "RAM offset embedded in movw");
    require(obj.dataSize == 12, "dataSize " + std::to_string(obj.dataSize));
    bool sawV = false, sawF = false;
    for (const auto &s : obj.symbols) {
        if (s.name == "v") sawV = s.isDefined && s.isData && s.value == 4;
        if (s.name == "f") sawF = s.isDefined && !s.isData && s.value == 0;
    }
    require(sawV, "RAM label is a data symbol at its RAM offset");
    require(sawF, "flash label is a text symbol");
    require(obj.machineType == rcc::kSTM32CoffMachine, "machine type");
}

void testRejections() {
    expectError("frob r0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("addzz r0,r1,r2\n", "invalid suffix 'zz' on 'add'", "bad condition suffix");
    expectError("add r0\n", "takes 'rd, rn, operand2' or 'rd, operand2'", "too few operands");
    expectError("add r16,r1,r2\n", "must be a core register (r0-r15), not 'r16'", "bad register name");
    expectError("smlabb r0,r1,r2,r3\n", "ARMv7E-M DSP extension", "Cortex-M3 has no DSP extension");
    expectError("vadd.f32 s0,s1,s2\n", "floating-point/SIMD instruction", "Cortex-M3 has no FPU");
    expectError("setend be\n", "isn't an ARMv7-M instruction", "A-profile instruction");
    expectError("movl 5,r0\n", "invalid suffix 'l' on 'mov'", "old codegen pseudo-op");
    try {
        rcc::assembleSTM32("frob r0\n");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).rfind("STM32Assembler: ", 0) == 0, "error prefix names this target");
    }
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob r0\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob r0'", "error inside a mapped asm block");
    expectError("__asmline 7\n\nldr r0,[r1,4]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/stm32.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testMemoryLayout();
        testObjectRelocations();
        testRejections();
        testAsmLineMapping();
        std::cout << "stm32_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " reserved encodings rejected)\n";
    } catch (const std::exception &e) {
        std::cerr << "stm32_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
