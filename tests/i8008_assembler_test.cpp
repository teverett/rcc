#include "codegen/i8008/I8008Assembler.h"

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

// Records a manifest mismatch instead of stopping, so one run reports every failing entry.
void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
}

void expectBytes(const std::string &asmText, const std::vector<uint8_t> &bs, const std::string &label) {
    std::string got = rcc::assembleI8008(asmText);
    require(got == bytes(bs), label + ": got " + hex(got) + "expected " + hex(bytes(bs)));
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assembleI8008(asmText);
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

// Every entry of tests/isa/i8008.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where the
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
    require(checked > 450, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 70, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Every one of the 256 opcode bytes is either reached by exactly the mnemonic the MCS-8 table gives it, or is a
// don't-care alias/undefined byte no mnemonic produces.
void testOpcodeSpace() {
    static const char *const regs = "abcdehlm";
    std::vector<int> producedBy(256, 0);
    auto note = [&](const std::string &text) {
        std::string out = rcc::assembleI8008(text + "\n");
        require(!out.empty(), "'" + text + "' assembled to nothing");
        producedBy[static_cast<uint8_t>(out[0])]++;
    };
    for (int d = 0; d < 8; d++) {
        for (int s = 0; s < 8; s++) {
            if (d != 7 || s != 7) note(std::string("l") + regs[d] + regs[s]);
        }
        note(std::string("l") + regs[d] + "i 0");
    }
    for (int r = 1; r <= 6; r++) {
        note(std::string("in") + regs[r]);
        note(std::string("dc") + regs[r]);
    }
    const char *alu[] = {"ad", "ac", "su", "sb", "nd", "xr", "or", "cp"};
    for (const char *op : alu) {
        for (int r = 0; r < 8; r++) note(std::string(op) + regs[r]);
        note(std::string(op) + "i 0");
    }
    for (const char *m : {"rlc", "rrc", "ral", "rar", "ret", "hlt", "jmp 0", "cal 0"}) note(m);
    for (const char *c : {"c", "z", "s", "p"}) {
        for (const char *p : {"jf", "jt", "cf", "ct"}) note(std::string(p) + c + " 0");
        for (const char *p : {"rf", "rt"}) note(std::string(p) + c);
    }
    for (int n = 0; n < 8; n++) note("rst " + std::to_string(n));
    for (int p = 0; p < 8; p++) note("inp " + std::to_string(p));
    for (int p = 8; p < 32; p++) note("out " + std::to_string(p));

    int defined = 0;
    for (int b = 0; b < 256; b++) {
        bool undefined = b == 0x22 || b == 0x2A || b == 0x32 || b == 0x3A || b == 0x38 || b == 0x39;
        bool alias = b == 0x01 || b == 0xFF || ((b & 0xC7) == 0x07 && b != 0x07) || ((b & 0xC7) == 0x44 && b != 0x44) ||
                     ((b & 0xC7) == 0x46 && b != 0x46);
        if (undefined || alias) {
            require(producedBy[b] == 0, "opcode " + hex(std::string(1, static_cast<char>(b))) + "is produced but shouldn't be");
            continue;
        }
        require(producedBy[b] == 1, "opcode " + hex(std::string(1, static_cast<char>(b))) + "produced " +
                                        std::to_string(producedBy[b]) + " times");
        defined++;
    }
    require(defined == 256 - 6 - 2 - 7 - 7 - 7, "defined opcode count " + std::to_string(defined));
}

void testCodegenSequences() {
    // I8008Codegen.cpp's pointAt()/storeImmediate16()/addConstToHL() and the linker's entry sequence.
    expectBytes("ac = 15360\nmvihi h, ac\nmvilo l, ac\nmvilo a, 15372\nmov m, a\nmvihi a, 15372\nmov m, a\n",
                {0x2E, 0x3C, 0x36, 0x00, 0x06, 0x0C, 0xF8, 0x06, 0x3C, 0xF8}, "pointAt and storeImmediate16");
    expectBytes("mov a, l\nadi 2\nmov l, a\nmov a, h\naci 0\nmov h, a\n", {0xC6, 0x04, 0x02, 0xF0, 0xC5, 0x0C, 0x00, 0xE8},
                "addConstToHL");
    expectBytes("f: ral\nrar\njtc f\njfz f\ncal f\nret\n", {0x12, 0x1A, 0x60, 0x00, 0x00, 0x48, 0x00, 0x00, 0x46, 0x00, 0x00, 0x07},
                "shift, branch and call");
}

void testMixedSpellings() {
    expectBytes("add\nadd d\n", {0x83, 0x83}, "classic ADD and 8080 add d are the same byte");
    expectBytes("cpe\ncpe 0x10\n", {0xBC, 0x7A, 0x10, 0x00}, "classic CPE (compare E) vs 8080 cpe (call if parity even)");
    expectBytes("sub\nsub b\nsbb\nsbb b\n", {0x91, 0x91, 0x99, 0x99}, "SUB/SBB in both spellings");
    expectBytes("ora\nora a\nxra\nxra a\n", {0xB0, 0xB0, 0xA8, 0xA8}, "ORA/XRA in both spellings");
    expectBytes("adc\nadc c\n", {0x82, 0x8A}, "classic ADC (add C) vs 8080 adc c (add C with carry)");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleI8008Object("jmp ext\nmvihi h, local\nmvilo l, local\nlocal: cal local\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].type == rcc::kI8008RelocAbs16 && obj.relocations[0].offset == 1 &&
                obj.relocations[0].symbolName == "ext",
            "jmp ext relocation");
    require(obj.relocations[1].type == rcc::kI8008RelocAbs16Hi && obj.relocations[1].offset == 4 &&
                obj.relocations[1].symbolName == "..",
            "mvihi relocation");
    require(obj.relocations[2].type == rcc::kI8008RelocAbs16Lo && obj.relocations[2].offset == 6 &&
                obj.relocations[2].symbolName == "..",
            "mvilo relocation");
    require(obj.relocations[3].type == rcc::kI8008RelocAbs16 && obj.relocations[3].offset == 8 &&
                obj.relocations[3].symbolName == "..",
            "cal local relocation");
    bool threw = false;
    try {
        rcc::assembleI8008Object("mvi a, ext\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("a relocatable address doesn't fit in a byte - use mvilo/mvihi") !=
                std::string::npos;
    }
    require(threw, "mvi of an external address must be rejected");
    threw = false;
    try {
        rcc::assembleI8008Object("L: inp L\n");
    } catch (const std::runtime_error &e) {
        threw = std::string(e.what()).find("'inp': the port number must be a constant, not an address") !=
                std::string::npos;
    }
    require(threw, "a relocatable port number must be rejected");
    rcc::ObjectFile eq = rcc::assembleI8008Object("k = 5\nmvi a, k\nout k+3\n");
    require(eq.relocations.empty(), "an equate needs no relocation");
}

void testAsmLineMapping() {
    expectError("hlt\n__asmline 40\n\n    hlt\n    inr a\n__asmline 0\n",
                "line 42: asm { ... }: 'inr' can't target 'a' - the 8008 can only increment/decrement b/c/d/e/h/l in "
                "'inr a'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nmvi b, ]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("__asmline 3\njmp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'jmp away'",
                "pass-two error inside a mapped asm block");
    try {
        rcc::assembleI8008("__asmline 7\nhlt\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/i8008.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testOpcodeSpace();
        testCodegenSequences();
        testMixedSpellings();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "i8008_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "i8008_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
