#include "codegen/i8080/I8080Assembler.h"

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
    std::string got = rcc::assembleI8080(asmText);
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
    expectError([&] { rcc::assembleI8080(asmText); }, needle, label);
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

// Every entry of tests/isa/i8080.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where the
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
    require(checked > 270, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 120, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Every one of the 256 opcode bytes is either produced by exactly one mnemonic/operand combination, or is one of
// the 12 undocumented opcodes no mnemonic produces.
void testOpcodeSpace() {
    static const char *const regs = "bcdehlma";
    static const char *const pairsSP[] = {"b", "d", "h", "sp"};
    static const char *const pairsPSW[] = {"b", "d", "h", "psw"};
    std::vector<int> producedBy(256, 0);
    auto note = [&](const std::string &text) {
        std::string out = rcc::assembleI8080(text + "\n");
        require(!out.empty(), "'" + text + "' assembled to nothing");
        producedBy[static_cast<uint8_t>(out[0])]++;
    };
    for (int d = 0; d < 8; d++) {
        for (int s = 0; s < 8; s++) {
            if (d != 6 || s != 6) note(std::string("mov ") + regs[d] + ", " + regs[s]);
        }
        note(std::string("mvi ") + regs[d] + ", 0");
        note(std::string("inr ") + regs[d]);
        note(std::string("dcr ") + regs[d]);
    }
    for (const char *op : {"add", "adc", "sub", "sbb", "ana", "xra", "ora", "cmp"}) {
        for (int r = 0; r < 8; r++) note(std::string(op) + " " + regs[r]);
    }
    for (const char *op : {"adi", "aci", "sui", "sbi", "ani", "xri", "ori", "cpi", "in", "out"}) note(std::string(op) + " 0");
    for (const char *p : pairsSP) {
        note(std::string("lxi ") + p + ", 0");
        note(std::string("inx ") + p);
        note(std::string("dcx ") + p);
        note(std::string("dad ") + p);
    }
    for (const char *p : pairsPSW) {
        note(std::string("push ") + p);
        note(std::string("pop ") + p);
    }
    for (const char *p : {"b", "d"}) {
        note(std::string("ldax ") + p);
        note(std::string("stax ") + p);
    }
    for (const char *m : {"lda 0", "sta 0", "lhld 0", "shld 0", "jmp 0", "call 0", "ret", "xchg", "xthl", "sphl", "pchl",
                          "daa", "rlc", "rrc", "ral", "rar", "cma", "stc", "cmc", "ei", "di", "hlt", "nop"}) {
        note(m);
    }
    for (const char *c : {"nz", "z", "nc", "c", "po", "pe", "p", "m"}) {
        note(std::string("j") + c + " 0");
        note(std::string("c") + c + " 0");
        note(std::string("r") + c);
    }
    for (int n = 0; n < 8; n++) note("rst " + std::to_string(n));

    int defined = 0;
    for (int b = 0; b < 256; b++) {
        bool undocumented = ((b & 0xC7) == 0x00 && b != 0x00) || b == 0xCB || b == 0xD9 || b == 0xDD || b == 0xED ||
                            b == 0xFD;
        std::string code = hex(std::string(1, static_cast<char>(b)));
        if (undocumented) {
            require(producedBy[b] == 0, "undocumented opcode " + code + "is produced");
            continue;
        }
        require(producedBy[b] == 1, "opcode " + code + "produced " + std::to_string(producedBy[b]) + " times");
        defined++;
    }
    require(defined == 244, "defined opcode count " + std::to_string(defined));
}

void testCodegenSequences() {
    // I8080Codegen.cpp's genFunction() prologue/emitEpilogue() and the linker's entry sequence.
    expectBytes("org 0x100\n_start: lxi sp, 65280\ncall f\nlhld ac\nhalt: jmp halt\n"
                "f: lhld fp\npush h\nlxi h, 0\ndad sp\nshld fp\nlxi d, -5\ndad d\nsphl\n"
                "lhld fp\nsphl\npop h\nshld fp\nret\nac: db 0, 0\nfp: db 0, 0\n",
                {0x31, 0x00, 0xFF, 0xCD, 0x0C, 0x01, 0x2A, 0x25, 0x01, 0xC3, 0x09, 0x01, 0x2A, 0x27, 0x01, 0xE5,
                 0x21, 0x00, 0x00, 0x39, 0x22, 0x27, 0x01, 0x11, 0xFB, 0xFF, 0x19, 0xF9, 0x2A, 0x27, 0x01, 0xF9,
                 0xE1, 0x22, 0x27, 0x01, 0xC9, 0x00, 0x00, 0x00, 0x00},
                "entry sequence, prologue and epilogue");
    expectBytes("lda wb0+1\nmov b,a\nlda wa0+1\nadc b\nsta wa0+1\nwa0: db 0, 0\nwb0: db 0, 0\n",
                {0x3A, 0x0E, 0x00, 0x47, 0x3A, 0x0C, 0x00, 0x88, 0x32, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00},
                "wide add's byte-at-a-time carry chain");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleI8080Object("jmp ext\nlxi h, local\nlocal: call local\nlda ext+3\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "jmp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "lxi local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "call local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "ext", "lda ext+3 relocation");
    require(static_cast<uint8_t>(obj.textBytes[10]) == 3 && obj.textBytes[11] == 0, "ext+3 keeps its addend");
    for (const auto &r : obj.relocations) require(r.type == rcc::kI8080RelocAbs16, "relocation kind");

    rcc::ObjectFile grouped = rcc::assembleI8080Object("lhld (ext+2)\n");
    require(grouped.relocations.size() == 1 && grouped.relocations[0].symbolName == "ext",
            "an external inside parentheses still gets its relocation");
    rcc::ObjectFile diff = rcc::assembleI8080Object("a1: nop\na2: nop\nlxi h, a2-a1\nmvi a, a2-a1\n");
    require(diff.relocations.empty(), "the difference of two labels is a constant");
    require(static_cast<uint8_t>(diff.textBytes[3]) == 1 && static_cast<uint8_t>(diff.textBytes[6]) == 1,
            "label difference value");

    auto object = [](const std::string &text) { return [text] { rcc::assembleI8080Object(text); }; };
    expectError(object("mvi a, ext\n"), "'mvi': a relocatable address doesn't fit in a byte", "mvi of an external");
    expectError(object("L: cpi L\n"), "'cpi': a relocatable address doesn't fit in a byte", "cpi of a local label");
    expectError(object("L: out L\n"), "'out': the port number must be a constant, not an address", "relocatable port");
    expectError(object("rst ext\n"), "'rst': the restart vector must be a constant", "relocatable rst");
    expectError(object("L: db L\n"), "'db': a relocatable address doesn't fit in a byte", "relocatable db");
    expectError(object("lxi h, 0-ext\n"), "external symbol 'ext' can't be subtracted", "subtracted external");
    expectError(object("lxi h, e1+e2\n"), "only one external symbol", "two externals");
    expectError(object("L: lxi h, L+L\n"), "can't patch", "a local address counted twice");
    expectError(object("L: jmp ext+L\n"), "adds a local address to external symbol 'ext'", "local plus external");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    inx psw\n__asmline 0\n",
                "line 42: asm { ... }: 'inx': 'psw' isn't a register pair it accepts (b/d/h/sp) in 'inx psw'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nmvi b, ]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("__asmline 3\njmp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'jmp away'",
                "pass-two error inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nhlt\n", {0x00, 0x76}, "__asmline emits no bytes");
    try {
        rcc::assembleI8080("__asmline 7\nnop\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/i8080.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "i8080_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "i8080_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
