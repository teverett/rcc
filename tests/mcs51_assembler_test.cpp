#include "codegen/mcs51/MCS51Assembler.h"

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

std::string bytes(const std::vector<uint8_t> &bs) { return std::string(bs.begin(), bs.end()); }

std::string hex(const std::string &bs) {
    std::ostringstream o;
    for (char c : bs) o << std::hex << "0x" << static_cast<unsigned>(static_cast<uint8_t>(c)) << " ";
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

void expectBytes(const std::string &asmText, const std::vector<uint8_t> &bs, const std::string &label) {
    std::string got = rcc::assembleMCS51(asmText);
    require(got == bytes(bs), label + ": got " + hex(got) + "expected " + hex(bytes(bs)));
}

void expectError(const std::function<void()> &assemble, const std::string &needle, const std::string &label) {
    try {
        assemble();
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    expectError([&] { rcc::assembleMCS51(asmText); }, needle, label);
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

// Every entry of tests/isa/mcs51.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where the
// example's own lines are separated by " | " and a rejected entry's last field is `REJECT <error text>`.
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
        if (last == "REJECT" || last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        std::vector<uint8_t> bs;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) bs.push_back(static_cast<uint8_t>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectBytes(asmText, bs, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked > 380, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 140, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Every opcode byte except 0xA5 is produced by exactly one mnemonic/operand combination.
void testOpcodeSpace() {
    std::vector<int> producedBy(256, 0);
    auto note = [&](const std::string &text) {
        std::string out = rcc::assembleMCS51("L: " + text + "\n");
        require(!out.empty(), "'" + text + "' assembled to nothing");
        producedBy[static_cast<uint8_t>(out[0])]++;
    };
    std::vector<std::string> rn, ri;
    for (int n = 0; n < 8; n++) rn.push_back("r" + std::to_string(n));
    for (int i = 0; i < 2; i++) ri.push_back("@r" + std::to_string(i));
    for (const char *m : {"nop", "ret", "reti", "rr a", "rrc a", "rl a", "rlc a", "swap a", "da a", "mul ab", "div ab",
                          "clr a", "cpl a", "clr c", "cpl c", "setb c", "clr 0", "cpl 0", "setb 0", "inc a", "dec a",
                          "inc 0x30", "dec 0x30", "inc dptr", "ljmp 0", "lcall 0", "sjmp L", "jc L", "jnc L", "jz L",
                          "jnz L", "jbc 0, L", "jb 0, L", "jnb 0, L", "jmp @a+dptr", "movc a, @a+dptr", "movc a, @a+pc",
                          "movx a, @dptr", "movx @dptr, a", "push 0x30", "pop 0x30", "xch a, 0x30", "mov a, #0",
                          "mov a, 0x30", "mov 0x30, a", "mov 0x30, #0", "mov 0x30, 0x31", "mov dptr, #0", "mov c, 0",
                          "mov 0, c", "anl c, 0", "anl c, /0", "orl c, 0", "orl c, /0", "cjne a, #0, L",
                          "cjne a, 0x30, L", "djnz 0x30, L"}) {
        note(m);
    }
    for (int p = 0; p < 8; p++) {
        note("ajmp " + std::to_string(p << 8));
        note("acall " + std::to_string(p << 8));
    }
    for (const char *op : {"add", "addc", "subb", "orl", "anl", "xrl"}) {
        std::string o = op;
        note(o + " a, #0");
        note(o + " a, 0x30");
        for (const auto &r : ri) note(o + " a, " + r);
        for (const auto &r : rn) note(o + " a, " + r);
        if (o == "orl" || o == "anl" || o == "xrl") {
            note(o + " 0x30, a");
            note(o + " 0x30, #0");
        }
    }
    for (const auto &r : ri) {
        note("inc " + r);
        note("dec " + r);
        note("mov a, " + r);
        note("mov " + r + ", a");
        note("mov " + r + ", #0");
        note("mov " + r + ", 0x30");
        note("mov 0x30, " + r);
        note("movx a, " + r);
        note("movx " + r + ", a");
        note("xch a, " + r);
        note("xchd a, " + r);
        note("cjne " + r + ", #0, L");
    }
    for (const auto &r : rn) {
        note("inc " + r);
        note("dec " + r);
        note("mov a, " + r);
        note("mov " + r + ", a");
        note("mov " + r + ", #0");
        note("mov " + r + ", 0x30");
        note("mov 0x30, " + r);
        note("xch a, " + r);
        note("cjne " + r + ", #0, L");
        note("djnz " + r + ", L");
    }
    int defined = 0;
    for (int b = 0; b < 256; b++) {
        std::string code = hex(std::string(1, static_cast<char>(b)));
        if (b == 0xA5) {
            require(producedBy[b] == 0, "undefined opcode 0xa5 is produced");
            continue;
        }
        require(producedBy[b] == 1, "opcode " + code + "produced " + std::to_string(producedBy[b]) + " times");
        defined++;
    }
    require(defined == 255, "defined opcode count " + std::to_string(defined));
}

// MCS51Codegen.cpp's entry sequence, a pseudo-register move, and the division loop's idioms.
void testCodegenSequences() {
    std::string equates = rcc::kMCS51PseudoRegisterEquates;
    expectBytes("org 0\n" + equates + "_start: mov sp, #63\nmov dptr, #fs\nmov a, dpl\nmov _ssp, a\nlcall f\n"
                "mov a, _ac\nhalt: ljmp halt\nf: push _fp\nmov _fp, _ssp\nret\nfs: xdata 16\n",
                {0x75, 0x81, 0x3F, 0x90, 0x00, 0x00, 0xE5, 0x82, 0xF5, 0x3C, 0x12, 0x00, 0x12, 0xE5, 0x30, 0x02,
                 0x00, 0x0F, 0xC0, 0x3A, 0x85, 0x3C, 0x3A, 0x22},
                "entry sequence and prologue");
    expectBytes(equates + "mov a, _ac\nrlc a\nsubb a, acc\nmov _ac+1, a\nmov f0, c\njb f0, L\nL: djnz _lc, L\n"
                "orl _dx, #1\nmov _cx, b\njnb acc.7, L\n",
                {0xE5, 0x30, 0x33, 0x95, 0xE0, 0xF5, 0x31, 0x92, 0xD5, 0x20, 0xD5, 0x00, 0xD5, 0x3F, 0xFD, 0x43,
                 0x36, 0x01, 0x85, 0xF0, 0x34, 0x30, 0xE7, 0xF4},
                "sign extension and division idioms");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleMCS51Object(
        "ljmp ext\nmov dptr, #local\nlocal: lcall local\nmov dptr, #buf+2\ndw ext+3\nbuf: xdata 4\n");
    require(obj.relocations.size() == 5, "expected five relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "ljmp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "mov dptr,#local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "lcall local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "..d", "xdata relocation");
    require(obj.relocations[4].offset == 12 && obj.relocations[4].symbolName == "ext", "dw ext+3 relocation");
    for (const auto &r : obj.relocations) require(r.type == rcc::kMCS51RelocAbs16, "abs16 relocation kind");
    require(static_cast<uint8_t>(obj.textBytes[11]) == 2, "buf+2 keeps its addend");
    require(static_cast<uint8_t>(obj.textBytes[13]) == 3, "ext+3 keeps its addend");
    require(obj.dataSize == 4, "xdata size");

    rcc::ObjectFile page = rcc::assembleMCS51Object("nop\nL: ajmp L\nacall ext+5\n");
    require(page.relocations.size() == 2, "two addr11 relocations");
    require(page.relocations[0].offset == 1 && page.relocations[0].symbolName == "L" &&
                page.relocations[0].type == rcc::kMCS51RelocAddr11,
            "ajmp to a local label is relocated against the label");
    require(page.relocations[1].offset == 3 && page.relocations[1].symbolName == "ext" &&
                static_cast<uint8_t>(page.textBytes[4]) == 5,
            "acall ext+5 keeps its addend");

    std::vector<uint8_t> image = {0x00, 0x01, 0x00};
    rcc::patchMCS51Addr11(image, 1, 0x0FF0, 0x0800);
    require(image[1] == 0xE1 && image[2] == 0xF0, "addr11 patch encodes A10-A8 into the opcode");
    image = {0x11, 0x00};
    expectError([&] { rcc::patchMCS51Addr11(image, 0, 0x1000, 0x0FFC); }, "outside that instruction's 2K page",
                "addr11 patch outside the page");
    image = {0x01, 0x00};
    rcc::patchMCS51Addr11(image, 0, 0x0800, 0x07FE);
    require(image[0] == 0x01 && image[1] == 0x00, "addr11 page is the next instruction's");

    rcc::ObjectFile diff = rcc::assembleMCS51Object("a1: nop\na2: nop\nmov dptr, #a2-a1\nmov a, #a2-a1\n");
    require(diff.relocations.empty(), "the difference of two labels is a constant");

    auto object = [](const std::string &text) { return [text] { rcc::assembleMCS51Object(text); }; };
    expectError(object("L: mov a, #L\n"), "a relocatable address can't be an 8-bit immediate", "imm8 of a label");
    expectError(object("mov a, ext\n"), "undefined symbol 'ext' can't be a direct address", "direct external");
    expectError(object("sjmp ext\n"), "branch target 'ext' must be defined in this object", "short branch external");
    expectError(object("sjmp 5\n"), "branch target must be a label in this object", "short branch to a fixed address");
    expectError(object("ajmp 0x100\n"), "use ljmp/lcall", "ajmp to a fixed address");
    expectError(object("L: M: mov dptr, #L+M\n"), "can't add two relocatable addresses", "two labels added");
    expectError(object("mov dptr, #0-ext\n"), "can't subtract a relocatable address", "subtracted external");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    push a\n__asmline 0\n",
                "line 42: asm { ... }: 'push a' doesn't exist; use 'push acc' (direct address 0xE0) in 'push a'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nmov a, #[\n__asmline 0\n", "line 8: asm { ... }: unexpected character '['",
                "parse error inside a mapped asm block");
    expectError("__asmline 3\nljmp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'ljmp away'",
                "pass-two error inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nret\n", {0x00, 0x22}, "__asmline emits no bytes");
    try {
        rcc::assembleMCS51("__asmline 7\nnop\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/mcs51.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "mcs51_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "mcs51_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
