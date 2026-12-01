#include "codegen/m65c02/M65C02Assembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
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
    std::string got = rcc::assembleM65C02(asmText);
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
    expectError([&] { rcc::assembleM65C02(asmText); }, needle, label);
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

// Every entry of tests/isa/m65c02.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where
// the example's own lines are separated by " | " and a rejected entry's last field is `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    std::set<std::string> extensions;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        extensions.insert(trim(parts[2]));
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
    for (const char *e : {"6502", "65c02", "wdc", "rcc", "reserved", "invalid", "out-of-scope"}) {
        require(extensions.count(e), std::string("manifest has no '") + e + "' entries");
    }
    require(checked > 290, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 140, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Every mnemonic in every operand shape the dialect has (assembled at 0x1200, so 0x1234 is also a reachable
// branch target): each of the 212 defined W65C02S opcodes must be
// produced by exactly one of them, and none of the 44 reserved opcodes by any.
void testOpcodeSpace() {
    std::vector<std::string> mnemonics = {
        "adc", "and", "asl", "bcc", "bcs", "beq", "bit", "bmi", "bne", "bpl", "bra", "brk", "bvc", "bvs", "clc",
        "cld", "cli", "clv", "cmp", "cpx", "cpy", "dec", "dex", "dey", "eor", "inc", "inx", "iny", "jmp", "jsr",
        "lda", "ldx", "ldy", "lsr", "nop", "ora", "pha", "php", "phx", "phy", "pla", "plp", "plx", "ply", "rol",
        "ror", "rti", "rts", "sbc", "sec", "sed", "sei", "sta", "stp", "stx", "sty", "stz", "tax", "tay", "trb",
        "tsb", "tsx", "txa", "txs", "tya", "wai"};
    for (int b = 0; b < 8; b++) {
        for (const char *p : {"rmb", "smb", "bbr", "bbs"}) mnemonics.push_back(p + std::to_string(b));
    }
    const std::vector<std::pair<std::string, std::string>> shapes = {
        {"", ""},           {"i", " 0x12"},      {".z", " 0x12"},     {".z", " 0x12, x"},  {".z", " 0x12, y"},
        {"", " 0x1234"},    {"", " 0x1234, x"},  {"", " 0x1234, y"},  {"", " (0x12)"},     {"", " (0x12+x)"},
        {"", " (0x12), y"}, {"", " 0x12, 0x1234"},
    };
    std::vector<int> producedBy(256, 0);
    for (const auto &m : mnemonics) {
        for (const auto &[suffix, operand] : shapes) {
            if (m == "brk" && !operand.empty()) continue;  // any one-operand brk is BRK plus its signature byte
            if (m + suffix == "jmpi") continue;               // the JMP (abs) alias, not an immediate form
            std::string text = "org 0x1200\n" + m + suffix + operand + "\n";
            std::string out;
            try {
                out = rcc::assembleM65C02(text);
            } catch (const std::runtime_error &) {
                continue;
            }
            require(!out.empty(), "'" + m + suffix + operand + "' assembled to nothing");
            producedBy[static_cast<uint8_t>(out[0])]++;
        }
    }
    auto reserved = [](int op) {
        int lo = op & 0x0F;
        return (lo == 0x02 && (op & 0x10) == 0 && op != 0xA2) || lo == 0x03 || (lo == 0x0B && op != 0xCB && op != 0xDB) || op == 0x44 || op == 0x54 ||
               op == 0xD4 || op == 0xF4 || op == 0x5C || op == 0xDC || op == 0xFC;
    };
    int defined = 0;
    for (int op = 0; op < 256; op++) {
        std::string code = hex(std::string(1, static_cast<char>(op)));
        if (reserved(op)) {
            require(producedBy[op] == 0, "reserved opcode " + code + "is produced");
            continue;
        }
        require(producedBy[op] == 1,
                "opcode " + code + "produced " + std::to_string(producedBy[op]) + " times");
        defined++;
    }
    require(defined == 212, "defined opcode count " + std::to_string(defined));
}

void testCodegenSequences() {
    // M65C02LinkerFactory.cpp's entry sequence, assembled at the raw load address.
    expectBytes("org 0x0600\nac = 2\nsp = 10\nfp = 12\n_start:\nldai 61440\nsta sp\nldai_hi 61440\nsta sp+1\n"
                "stzp fp\nstzp fp+1\njsr fn_main\nlda ac\nhalt:\njmp halt\nfn_main:\nrts\n",
                {0xA9, 0x00, 0x8D, 0x0A, 0x00, 0xA9, 0xF0, 0x8D, 0x0B, 0x00, 0x64, 0x0C, 0x64, 0x0D, 0x20, 0x17,
                 0x06, 0xAD, 0x02, 0x00, 0x4C, 0x14, 0x06, 0x60},
                "entry sequence");
    // M65C02Codegen.cpp's call through a pointer: jsr to a local jmp (ptr), bra over it.
    expectBytes("org 0x0600\nptr = 0\njsr Lt\nbra Ld\nLt:\njmpi ptr\nLd:\nrts\n",
                {0x20, 0x05, 0x06, 0x80, 0x03, 0x6C, 0x00, 0x00, 0x60}, "call through a pointer");
    expectBytes("ptr = 0\nfp = 12\nldyi 1\nldaind fp\nsta ptr+1\nlda (fp), y\nsta.z ptr+1\n",
                {0xA0, 0x01, 0xB1, 0x0C, 0x8D, 0x01, 0x00, 0xB1, 0x0C, 0x85, 0x01}, "frame access, both spellings");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleM65C02Object("jmp ext\nlda local\nlocal: jsr local\nlda ext+3\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "jmp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "lda local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "jsr local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "ext", "lda ext+3 relocation");
    require(static_cast<uint8_t>(obj.textBytes[10]) == 3 && obj.textBytes[11] == 0, "ext+3 keeps its addend");
    for (const auto &r : obj.relocations) require(r.type == rcc::kM65C02RelocAbs16, "relocation kind");

    rcc::ObjectFile imm = rcc::assembleM65C02Object("L: ldai L\nldai_hi L\nldai ext+5\nldai_hi ext\nldai L+1\n");
    require(imm.relocations.size() == 5, "five immediate relocations");
    for (size_t i = 0; i < 5; i++) require(imm.relocations[i].offset == 2 * i + 1, "immediate relocation site");
    require(imm.relocations[0].symbolName == "L" && imm.relocations[0].type == rcc::kM65C02RelocAbsLo8, "ldai L");
    require(imm.relocations[1].symbolName == "L" && imm.relocations[1].type == rcc::kM65C02RelocAbsHi8, "ldai_hi L");
    require(imm.relocations[2].symbolName == "ext" && static_cast<uint8_t>(imm.textBytes[5]) == 5, "ldai ext+5");
    require(imm.relocations[4].symbolName == "L" && static_cast<uint8_t>(imm.textBytes[9]) == 1, "ldai L+1");

    rcc::ObjectFile diff = rcc::assembleM65C02Object("a1: nop\na2: nop\nlda a2-a1\nldai a2-a1\nbeq a1\n");
    require(diff.relocations.empty(), "the difference of two labels is a constant, a branch is position-independent");
    require(static_cast<uint8_t>(diff.textBytes[3]) == 1 && static_cast<uint8_t>(diff.textBytes[6]) == 1,
            "label difference value");

    rcc::ObjectFile zp = rcc::assembleM65C02Object("ac = 2\nlda.z ac\nlda (ac), y\nsmb0 ac\n");
    require(zp.relocations.empty(), "equates are constants");

    auto object = [](const std::string &text) { return [text] { rcc::assembleM65C02Object(text); }; };
    expectError(object("lda.z ext\n"), "must be a constant zero-page address", "zero-page external");
    expectError(object("L: lda (L), y\n"), "must be a constant zero-page address", "zero-page local label");
    expectError(object("beq ext\n"), "target must be a label in this same object", "branch to an external");
    expectError(object("bbr0 2, ext\n"), "target must be a label in this same object", "bbr to an external");
    expectError(object("beq 0x1234\n"), "target must be a label in this same object", "branch to a constant");
    expectError(object("L: ldai_hi L+1\n"), "high byte of a relocatable address plus an offset", "hi byte + offset");
    expectError(object("ldai_hi ext-1\n"), "high byte of a relocatable address plus an offset", "hi byte - offset");
    expectError(object("L: db L\n"), "'db' value can't be an address", "relocatable db");
    expectError(object("lda 0-ext\n"), "external symbol 'ext' can't be subtracted", "subtracted external");
    expectError(object("lda e1+e2\n"), "only one external symbol", "two externals");
    expectError(object("L: lda L+L\n"), "can't patch", "a local address counted twice");
    expectError(object("L: jmp ext+L\n"), "adds a local address to external symbol 'ext'", "local plus external");
    expectError(object("L: times (L) db 0\n"), "must be a constant", "relocatable times count");
    rcc::ObjectFile hi = rcc::assembleM65C02Object("L: ldai_hi L+0x100\n");
    require(hi.relocations.size() == 1 && static_cast<uint8_t>(hi.textBytes[1]) == 1,
            "a whole-page offset's high byte carries exactly");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    stx 0x1234, x\n__asmline 0\n",
                "line 42: asm { ... }: 'stx' has no absolute,X addressing mode in 'stx 0x1234, x'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nlda ]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("__asmline 3\njmp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'jmp away'",
                "pass-two error inside a mapped asm block");
    expectError("__asmline 5\nfrob 1\n__asmline 0\n", "line 5: asm { ... }: unknown instruction 'frob' in 'frob 1'",
                "unknown mnemonic inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nrts\n", {0xEA, 0x60}, "__asmline emits no bytes");
    try {
        rcc::assembleM65C02("__asmline 7\nnop\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/m65c02.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "m65c02_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "m65c02_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
