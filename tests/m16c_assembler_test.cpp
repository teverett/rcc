#include "codegen/m16c/M16cAssembler.h"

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
    for (unsigned char c : bytes) o << std::hex << "0x" << static_cast<int>(c) << " ";
    return o.str();
}

std::string toBytes(const std::vector<int> &bs) {
    std::string s;
    for (int b : bs) s.push_back(static_cast<char>(b));
    return s;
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

void expectBytes(const std::string &asmText, const std::vector<int> &bs, const std::string &label) {
    std::string got = rcc::assembleM16c(asmText);
    require(got == toBytes(bs), label + ": got " + hex(got) + "expected " + hex(toBytes(bs)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleM16c(asmText);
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

// Every entry of tests/isa/m16c.txt: `mnemonic | form | real syntax | example... | bytes`, where
// the example's own lines are separated by " | " and a rejected entry's last field is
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
        std::string label = "manifest '" + trim(raw) + "'";
        if (last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.substr(7), label); });
            rejected++;
            continue;
        }
        std::vector<int> bs;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) bs.push_back(static_cast<int>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectBytes(asmText, bs, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked > 1500, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 100, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testCodegenSequences() {
    // M16cCodegen.cpp's entry, frame, wide-value and call shapes.
    expectBytes("ldc 57344,sp\njsr.a 0x40a\nhalt: jmp halt\n", {0xEB, 0x50, 0x00, 0xE0, 0xFD, 0x0A, 0x04, 0x00, 0xFE, 0xFF},
                "entry sequence");
    expectBytes("enter 4\nmov.w [fb+5],r0\nmov.w r0,[fb-2]\nexitd\n",
                {0x7C, 0xF2, 0x04, 0x73, 0xB0, 0x05, 0x73, 0x0B, 0xFE, 0x7D, 0xF2}, "frame access");
    expectBytes("stc sp,a1\nadd.w [a1+0],[a1+4]\nadc.w [a1+2],[a1+6]\nadd.w 4,sp\n",
                {0x7B, 0xD5, 0xA1, 0x99, 0x00, 0x04, 0xB1, 0x99, 0x02, 0x06, 0x7D, 0xB4}, "wide add");
    expectBytes("mov.w r0,a0\nmov.w 0,a1\njsri.a a1a0\n", {0x73, 0x04, 0xD9, 0x05, 0x7D, 0x14}, "indirect call");
    expectBytes("mov.b r0l,r1h\nneg.b r1h\nsha.w r1h,r0\nexts.w r0\ndiv.w r1\n",
                {0x72, 0x03, 0x74, 0x53, 0x75, 0xF0, 0x7C, 0xF3, 0x77, 0xD1}, "shift and divide");
}

void testRelaxation() {
    // A jmp grows as the code between it and its target grows, and a later pass may push an
    // earlier jump over a size boundary.
    std::string body;
    for (int i = 0; i < 126; i++) body += "nop\n";
    expectBytes("jmp L\n" + body + "L: nop\n", [&] {
        std::vector<int> v = {0xFE, 0x7F};
        for (int i = 0; i < 127; i++) v.push_back(0x04);
        return v;
    }(), "jmp.b at its forward limit");
    expectBytes("jmp L\n" + body + "nop\nL: nop\n", [&] {
        std::vector<int> v = {0xF4, 0x81, 0x00};
        for (int i = 0; i < 128; i++) v.push_back(0x04);
        return v;
    }(), "jmp.w just past it");
    // jmp L2 needs .w (its target is 200 bytes beyond L1), which pushes L1 one byte past jmp L1's
    // .b reach, so jmp L1 grows to .w as well.
    std::string body124, body200;
    for (int i = 0; i < 124; i++) body124 += "nop\n";
    for (int i = 0; i < 200; i++) body200 += "nop\n";
    expectBytes("jmp L1\njmp L2\n" + body124 + "L1: nop\n" + body200 + "L2: nop\n", [&] {
        std::vector<int> v = {0xF4, 0x81, 0x00, 0xF4, 0x47, 0x01};
        for (int i = 0; i < 326; i++) v.push_back(0x04);
        return v;
    }(), "relaxation cascade");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleM16cObject("jsr.a ext\njmp.a local\nmov.w g,r0\nmova g,a0\nlocal: rts\ng: dw ext\n");
    require(obj.relocations.size() == 5, "expected five relocations, got " + std::to_string(obj.relocations.size()));
    auto check = [&](size_t i, uint16_t type, uint32_t off, const std::string &sym) {
        const auto &r = obj.relocations[i];
        require(r.type == type && r.offset == off && r.symbolName == sym,
                "relocation " + std::to_string(i) + ": type " + std::to_string(r.type) + " offset " +
                    std::to_string(r.offset) + " symbol " + r.symbolName);
    };
    check(0, rcc::kM16cRelocAbs24, 1, "ext");
    check(1, rcc::kM16cRelocAbs24, 5, "..");
    check(2, rcc::kM16cRelocAbs16, 10, "..");
    check(3, rcc::kM16cRelocAbs16, 14, "..");
    check(4, rcc::kM16cRelocAbs16, 17, "ext");
    require(obj.textBytes.size() == 19, "object text size " + std::to_string(obj.textBytes.size()));
    // A bare jsr/jmp to another object's symbol is always the absolute form.
    rcc::ObjectFile far = rcc::assembleM16cObject("jsr ext\njmp ext\n");
    require(far.textBytes.size() == 8 && far.relocations.size() == 2, "sizeless jsr/jmp to an external symbol");
    bool threw = false;
    try {
        rcc::assembleM16cObject("jmp.w ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("isn't defined in this file") != std::string::npos;
    }
    require(threw, "a relative jump to an external symbol must be rejected");
    // A same-file relative jump needs no relocation: it doesn't move with the object's base.
    rcc::ObjectFile rel = rcc::assembleM16cObject("L: jsr.w L\njeq L\n");
    require(rel.relocations.empty(), "pc-relative jumps within one object have no relocation");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    inc.w r0\n__asmline 0\n",
                "line 42: asm { ... }: 'inc.w' only takes a0 or a1 in 'inc.w r0'", "error inside a mapped asm block");
    expectError("__asmline 7\n\nmov.w [r1],r0\n__asmline 0\n", "line 8: asm { ... }: 'r1' can't be a base register",
                "operand error inside a mapped asm block");
    expectError("__asmline 7\n\nmov.w ],r0\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("org 0x400\n__asmline 3\njeq L\norg 0x500\nL: nop\n__asmline 0\n",
                "line 3: asm { ... }: 'jeq' displacement 255 is out of range", "pass-two error inside a mapped asm block");
    try {
        rcc::assembleM16c("__asmline 7\nnop\n__asmline 0\nfrob r1\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/m16c.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testCodegenSequences();
        testRelaxation();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "m16c_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "m16c_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
