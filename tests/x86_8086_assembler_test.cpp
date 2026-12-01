#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "codegen/x86_8086/I8086Assembler.h"
#include "linker/GenericLinker.h"

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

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

std::string asm86(const std::string &text) { return rcc::assembleI8086(text, rcc::I8086OutputFormat::Bin); }
std::string asm286(const std::string &text) { return rcc::assembleI286(text, rcc::I8086OutputFormat::Bin); }

void expectBytes(const std::function<std::string()> &assemble, const std::string &want, const std::string &label) {
    std::string got;
    try {
        got = assemble();
    } catch (const std::runtime_error &e) {
        throw std::runtime_error(label + ": threw " + e.what());
    }
    require(got == want, label + ": got " + hex(got) + "expected " + hex(want));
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

// Every entry of tests/isa/x86_8086.txt: `mnemonic | form | variant | syntax | example... | bytes`.
// An 8086/rcc entry must assemble to its bytes for both the 8086 and the 80286; an 80286 entry
// only for the 80286, and the 8086 must reject it. A REJECT entry must fail on the processors
// its variant names, with the given text in the message.
void testManifest(const std::string &path) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0, only286 = 0, rejected = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        std::string variant = trim(parts[2]);
        std::string text;
        for (size_t i = 4; i + 1 < parts.size(); i++) text += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        std::string label = "manifest '" + trim(raw).substr(0, 160) + "'";
        bool is286 = variant == "80286" || variant == "rcc286";
        if (last.rfind("REJECT", 0) == 0) {
            std::string needle = last.size() > 7 ? last.substr(7) : "";
            collect([&] { expectError([&] { asm286(text); }, needle, label + " (80286)"); });
            collect([&] { expectError([&] { asm86(text); }, is286 ? "" : needle, label + " (8086)"); });
            rejected++;
            continue;
        }
        std::string want;
        std::istringstream stream(last);
        std::string tok;
        while (stream >> tok) want.push_back(static_cast<char>(std::stoul(tok, nullptr, 16)));
        collect([&] { expectBytes([&] { return asm286(text); }, want, label + " (80286)"); });
        if (is286) {
            collect([&] { expectError([&] { asm86(text); }, "80286 instruction", label + " (8086 gate)"); });
            only286++;
        } else {
            collect([&] { expectBytes([&] { return asm86(text); }, want, label + " (8086)"); });
        }
        checked++;
    }
    require(checked > 600, "manifest had only " + std::to_string(checked) + " encodings");
    require(only286 > 60, "manifest had only " + std::to_string(only286) + " 80286 entries");
    require(rejected > 80, "manifest had only " + std::to_string(rejected) + " rejections");
    std::cout << checked << " encodings (" << only286 << " 80286-only), " << rejected << " rejections\n";
}

// The ModRM r/m field's 24 memory forms, the [bp] special case, and operand order.
void testEffectiveAddresses() {
    const char *eas[] = {"bx+si", "bx+di", "bp+si", "bp+di", "si", "di", "bp", "bx"};
    for (int rm = 0; rm < 8; rm++) {
        std::string ea = eas[rm];
        if (rm != 6) {
            expectBytes([&] { return asm86("mov cx, [" + ea + "]\n"); },
                        std::string{'\x8B', static_cast<char>(0x08 | rm)}, "mod 00 " + ea);
        }
        expectBytes([&] { return asm86("mov cx, [" + ea + "+1]\n"); },
                    std::string{'\x8B', static_cast<char>(0x48 | rm), '\x01'}, "mod 01 " + ea);
        expectBytes([&] { return asm86("mov cx, [" + ea + "+0x100]\n"); },
                    std::string{'\x8B', static_cast<char>(0x88 | rm), '\x00', '\x01'}, "mod 10 " + ea);
    }
    expectBytes([] { return asm86("mov cx, [bp]\n"); }, std::string("\x8B\x4E\x00", 3), "[bp] needs disp8 0");
    expectBytes([] { return asm86("mov cx, [si+bx]\n"); }, std::string("\x8B\x08", 2), "index before base");
    expectBytes([] { return asm86("mov cx, [5+di+bp]\n"); }, std::string("\x8B\x4B\x05", 3), "disp first");
    expectBytes([] { return asm86("org 0x300\nL: mov cx, [bx+L]\n"); }, std::string("\x8B\x8F\x00\x03", 4),
                "a symbol displacement is always 16 bits");
}

// The conditional-jump relaxation keeps a nearby target short and turns a distant one into
// the reversed condition around a near jmp, in both directions.
void testJumpRelaxation() {
    expectBytes([] { return asm86("je L\ntimes (127) db 0x90\nL:\n"); },
                std::string("\x74\x7F", 2) + std::string(127, '\x90'), "je reaching +127 stays short");
    expectBytes([] { return asm86("je L\ntimes (128) db 0x90\nL:\n"); },
                std::string("\x75\x03\xE9\x80\x00", 5) + std::string(128, '\x90'), "je beyond +127 relaxes");
    expectBytes([] { return asm86("L: times (200) db 0x90\njl L\n"); },
                std::string(200, '\x90') + std::string("\x7D\x03\xE9\x33\xFF", 5), "backward jl relaxes");
}

// Object-mode relocations: local addresses relocate against "..", external symbols keep
// their addend in the field (both absolute and call/jmp-relative), and a difference of two
// local addresses needs no relocation.
void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleI8086Object(
        "call ext+4\nmov ax, local\nlocal: mov bx, [ext+2]\ndw local-$$\njmp ext\n");
    require(obj.relocations.size() == 4, "expected 4 relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext" &&
                obj.relocations[0].type == rcc::kI8086RelocRel16,
            "call ext+4 relocation");
    require(obj.textBytes[1] == 4 && obj.textBytes[2] == 0, "call ext+4 keeps its addend");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "mov ax, local relocation");
    require(obj.relocations[2].offset == 8 && obj.relocations[2].symbolName == "ext" &&
                obj.relocations[2].type == rcc::kI8086RelocAbs16,
            "[ext+2] relocation");
    require(obj.textBytes[8] == 2, "[ext+2] keeps its addend");
    require(obj.relocations[3].offset == 13 && obj.relocations[3].symbolName == "ext", "jmp ext relocation");
    require(obj.textBytes[10] == 6 && obj.textBytes[11] == 0, "local-$$ is a plain constant");

    std::vector<uint8_t> image(4, 0);
    image[1] = 4;
    rcc::RelocKinds::patchRel16(image, 1, 0x2000, 0x1000);
    require(image[1] == 0x02 && image[2] == 0x10, "patchRel16 adds the field's addend (0x2004 - (0x1000 + 2))");

    expectError([] { rcc::assembleI8086Object("L: mov al, L\n"); }, "relocatable address in an 8-bit field",
                "an object's own label in an 8-bit field");
    expectError([] { rcc::assembleI8086Object("je ext\n"); }, "short jump can't reach it",
                "a short jump to another object");
    expectError([] { rcc::assembleI8086Object("call 0x1234\n"); }, "can't be relocated",
                "a near call to a fixed address in an object");
    expectError([] { rcc::assembleI8086Object("dw 0-ext\n"); }, "can't be subtracted", "subtracting an external");
}

// An error inside an asm block names its C source line (via `__asmline`) and the statement.
void testSourceLines() {
    expectError([] { asm86("nop\n__asmline 40\nnop\nfoo ax\n__asmline 0\n"); },
                "line 41: asm { ... }: unsupported instruction 'foo' in 'foo ax'", "asm block error line");
    expectError([] { asm86("__asmline 7\nmov al, 300\n__asmline 0\n"); }, "line 7:", "range error line");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/x86_8086.txt";
    std::vector<std::pair<const char *, std::function<void()>>> tests = {
        {"manifest", [&] { testManifest(manifest); }},
        {"effective_addresses", testEffectiveAddresses},
        {"jump_relaxation", testJumpRelaxation},
        {"object_relocations", testObjectRelocations},
        {"source_lines", testSourceLines},
    };
    int failed = 0;
    for (auto &[name, fn] : tests) {
        failures.clear();
        try {
            fn();
        } catch (const std::runtime_error &e) {
            failures.push_back(e.what());
        }
        if (failures.empty()) {
            std::cout << "PASS " << name << "\n";
        } else {
            failed++;
            std::cout << "FAIL " << name << " (" << failures.size() << ")\n";
            for (const auto &f : failures) std::cout << "  " << f << "\n";
        }
    }
    return failed == 0 ? 0 : 1;
}
