#include "codegen/armm/ArmMAssembler.h"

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
    std::string got = rcc::assembleArmM(asmText);
    require(got == halfwords(hs), label + ": got " + hex(got) + "expected " + hex(halfwords(hs)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleArmM(asmText);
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

// Every entry of tests/isa/armm.txt: `mnemonic | form | extension | UAL | example... | halfwords`,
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
    require(checked > 700, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 70, "manifest had only " + std::to_string(rejected) + " reserved entries");
    return checked;
}

void testCodegenSequences() {
    // The prologue, frame access and call/return sequence ArmMCodegen.cpp emits.
    expectHalfwords("push lr\npush r7\nmov r7,sp\npush r0\npop r1\npop r7\npop pc\n",
                    {0xB500, 0xB480, 0x466F, 0xB401, 0xBC02, 0xBC80, 0xBD00}, "prologue/epilogue");
    expectHalfwords("movw r2,0x5678\nmovt r2,0x1234\nldr r0,[r2]\nldr r1,[r2+4]\nmuls r0,r1\nlsls r0,r0,2\n",
                    {0xF245, 0x6278, 0xF2C1, 0x2234, 0x6810, 0x6851, 0x4348, 0x0080}, "global load and arithmetic");
    expectHalfwords("ldrsb r0,[r2]\nldrsh r0,[r2]\nstrb r0,[r2]\nstrh r0,[r2]\n",
                    {0xF992, 0x0000, 0xF9B2, 0x0000, 0x7010, 0x8010}, "narrow loads and stores");
    expectHalfwords("adcs r1,r4\nsbcs r1,r5\nnegs r0,r0\nmvns r0,r0\norrs r0,r1\n",
                    {0x4161, 0x41A9, 0x4240, 0x43C0, 0x4308}, "flag-setting ALU forms");
    expectHalfwords("L: cmp r0,r1\nbeq L\nblx r2\nb L\n", {0x4288, 0xD0FD, 0x4790, 0xE7FB}, "compare and branch");
}

void testLabelOperands() {
    expectHalfwords("org 0x12340000\nmovw r0,x\nmovt r0,x\nx:\n", {0xF240, 0x0008, 0xF2C1, 0x2034}, "movw/movt label halves");
    expectHalfwords("k = 0x55\nmovs r0,k\nmovw r1,k\n", {0x2055, 0xF240, 0x0155}, "equate as immediate");
    expectHalfwords("ldr r0,[r1+k]\nk = 8\n", {0x6888}, "forward equate as offset");
    expectHalfwords("adr r0,L\nnop\nL:\n", {0xA000, 0xBF00}, "adr to an aligned label");
}

void testRelaxation() {
    // The inner branch's target is just out of 16-bit range; once it widens, the outer branch's
    // target moves out of range too, so both end up 32-bit.
    std::string text = "b L\nb M\n";
    for (int i = 0; i < 1023; i++) text += "nop\n";
    text += "L: nop\nnop\nM: nop\n";
    std::string got = rcc::assembleArmM(text);
    require(got.size() == 4 + 4 + 2 * 1023 + 6, "relaxation layout size " + std::to_string(got.size()));
    require((static_cast<uint8_t>(got[1]) & 0xF8) == 0xF0, "outer branch widens after the inner one does");
    require((static_cast<uint8_t>(got[5]) & 0xF8) == 0xF0, "inner branch widens");
    expectHalfwords("b L\nnop\nL: nop\n", {0xE000, 0xBF00, 0xBF00}, "short branch stays 16-bit");
    expectError("b.n L\norg 0x900\nL:\n", "out of 16-bit range", "explicit .n out of range");
    expectError("beq L\nnop\n", "undefined symbol 'L'", "undefined label");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleArmMObject("movw r0,ext\nmovt r0,ext\nbl fn\nb far\nb local\nlocal:\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kArmMRelocMovWLo && obj.relocations[0].offset == 0, "movw relocation");
    require(obj.relocations[1].type == rcc::kArmMRelocMovTHi && obj.relocations[1].offset == 4, "movt relocation");
    require(obj.relocations[2].type == rcc::kArmMRelocBranch && obj.relocations[2].offset == 8, "bl relocation");
    require(obj.relocations[3].type == rcc::kArmMRelocBranch && obj.relocations[3].offset == 12, "external b widens");
    require(obj.textBytes.size() == 18, "local b stays 16-bit, got " + std::to_string(obj.textBytes.size()) + " bytes");
    bool threw = false;
    try {
        rcc::assembleArmMObject("beq ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("conditional branch to external symbol 'ext'") != std::string::npos;
    }
    require(threw, "a conditional branch to an external symbol must be rejected");
    threw = false;
    try {
        rcc::assembleArmMObject("ldr r0,ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("PC-relative reference to external symbol 'ext'") != std::string::npos;
    }
    require(threw, "a literal load from an external symbol must be rejected");
}

// The linker's entry sequence builds the initial sp in r0: MOVW/MOVT with sp is UNPREDICTABLE.
void testStackPointerSetup() {
    expectError("movw sp,0\n", "'movw' operand 1 can't be sp or pc", "movw sp");
    expectError("movt sp,16\n", "'movt' operand 1 can't be sp or pc", "movt sp");
    expectHalfwords("movw r0,0\nmovt r0,16\nmov sp,r0\n", {0xF240, 0x0000, 0xF2C0, 0x0010, 0x4685}, "sp via r0");
}

// MOV (register) T1 splits a high destination into D:Rd (bit 7 and bits 2:0).
void testHighRegisterMove() {
    expectHalfwords("mov sp,r0\n", {0x4685}, "mov sp,r0");
    expectHalfwords("mov r8,r9\nmov lr,r3\nmov r7,sp\n", {0x46C8, 0x469E, 0x466F}, "mov high registers");
}

void testRejections() {
    expectError("frob r0\n", "unknown instruction 'frob'", "unknown mnemonic");
    expectError("addzz r0,r1,r2\n", "invalid suffix 'zz' on 'add'", "bad condition suffix");
    expectError("cmps r0,r1\n", "invalid suffix 's' on 'cmp'", "compare takes no S suffix");
    expectError("cbzeq r0,L\nL:\n", "'cbz' can't take a condition code", "cbz is unconditional");
    expectError("add.x r0,r1\n", "unknown width qualifier '.x'", "bad width qualifier");
    expectError("add r0\n", "takes 'rd, rn, operand2' or 'rd, operand2'", "too few operands");
    expectError("mla r0,r1,r2\n", "takes 'rd, rn, rm, ra'", "too few mla operands");
    expectError("add r16,r1,r2\n", "must be a core register (r0-r15), not 'r16'", "bad register name");
    expectError("mul r0,r1,5\n", "must be a core register", "immediate where a register is needed");
    expectError("add r0,r1,r2,lsl r3\n", "no register-shifted register operand", "register-shifted register");
    expectError("ldr r0,r1\n", "must be an address", "register as address");
    expectError("ldr r0,[r1 4]\n", "expected '+' or '-' after the base register", "missing offset sign");
    expectError("ldr r0,[4]\n", "must start with a base register", "address without base");
    expectError("ldr r0,[r1+4],4\n", "can't also have an offset", "pre and post offset");
    expectError("ldr r0,xb [r1]\n", "unknown address prefix 'xb'", "bad address prefix");
    expectError("ldm r0\n", "needs at least one register", "empty list");
    expectError("ldm r0,r5-r2\n", "runs backwards", "backward range");
    expectError("b r0\n", "must be a label", "branch to register");
    expectError("bx L\nL:\n", "must be a register", "bx label");
    expectError("it zz\nnop\n", "must be a condition", "bad IT condition");
    expectError("it eq\n", "IT block is missing its last 1 instruction(s)", "unfinished IT block");
    expectError("dmb foo\n", "'foo' isn't a valid 'dmb' option", "bad barrier option");
    expectError("mcr p16,0,r0,c0,c0,0\n", "a coprocessor (p0-p15)", "coprocessor 16");
    expectError("mcr p15,0,r0,c16,c0,0\n", "a coprocessor register (c0-c15)", "coprocessor register 16");
    expectError("mcr p15,8,r0,c0,c0,0\n", "out of range 0..7", "mcr opc1");
    expectError("cdp p1,0,c0,c0,c0\n", "takes 'coproc, opc1, crd, crn, crm, opc2'", "cdp without opc2");
    expectError("ldr r0,[r1+0x100000000]\n", "doesn't fit in 32 bits", "number too large");
    expectError("times (2) nop\n", "'times' isn't part of this target's dialect", "times");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    frob r0\n__asmline 0\n",
                "line 42: asm { ... }: unknown instruction 'frob' in 'frob r0'", "error inside a mapped asm block");
    expectError("__asmline 7\n\nldr r0,[r1,4]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    try {
        rcc::assembleArmM("__asmline 7\nnop\n__asmline 0\nfrob r1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/armm.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testLabelOperands();
        testRelaxation();
        testObjectRelocations();
        testStackPointerSetup();
        testHighRegisterMove();
        testRejections();
        testAsmLineMapping();
        std::cout << "armm_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " reserved encodings rejected)\n";
    } catch (const std::exception &e) {
        std::cerr << "armm_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
