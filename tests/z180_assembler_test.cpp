#include "codegen/z180/Z180Assembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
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
    std::string got = rcc::assembleZ180(asmText);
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
    expectError([&] { rcc::assembleZ180(asmText); }, needle, label);
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t");
    size_t e = s.find_last_not_of(" \t\r");
    return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}

// tests/isa/z80.txt's own REJECT needles quote the Z80 assembler's wording verbatim, which says
// "Z80" where this assembler's otherwise-identical messages (every one of Z80Assembler.cpp's
// `fail()` call sites, carried over unchanged - see Z180Assembler.h's own header comment) say
// "Z180" instead; this adapts a manifest needle for that one, mechanical wording difference
// without weakening the check to "some error happened".
std::string z80ToZ180(std::string s) {
    size_t pos = 0;
    while ((pos = s.find("Z80", pos)) != std::string::npos) {
        s.replace(pos, 3, "Z180");
        pos += 4;
    }
    return s;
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

// Every manifest entry whose Z80 behavior doesn't carry over to the Z180 unchanged: the Z180's
// own 13 mnemonics (tests/isa/z80.txt's entries for them check that the *Z80* rejects them -
// testZ180Extensions() below checks what the Z180 actually does instead), and every one of the
// Z80's undocumented opcodes (index-register halves, SLL, IN F,(C), OUT (C),0) that real Z180
// silicon doesn't implement (see Z180Assembler.cpp's foreignMnemonics()/asR8() comments) -
// testZ180Rejections() below checks that those are rejected, with a Z180-specific message that
// doesn't match what tests/isa/z80.txt expects of the *Z80* assembler for the same text.
bool excludedFromZ80Manifest(const std::string &mnemonic, const std::string &asmText) {
    static const std::unordered_set<std::string> z180OwnMnemonics = {
        "mlt", "tst", "tstio", "slp", "in0", "out0", "otim", "otimr", "otdm", "otdmr"};
    if (z180OwnMnemonics.count(mnemonic) || mnemonic == "sll") return true;
    for (const char *needle : {"ixh", "ixl", "iyh", "iyl", "f, [c]", "[c], 0"}) {
        if (asmText.find(needle) != std::string::npos) return true;
    }
    return false;
}

// Every entry of tests/isa/z80.txt except the ones excludedFromZ80Manifest() above flags: the
// Z180 implements the Z80's full *documented* instruction set unchanged (see Z180Assembler.h's
// own header comment), so every other byte-exact manifest entry - and every REJECT entry that
// isn't specific to an undocumented Z80 opcode or one of the Z180's own mnemonics - applies
// identically here. Same manifest format as tests/z80_assembler_test.cpp's testManifest():
// `mnemonic | form | extension | real syntax | example... | bytes`.
int testManifest(const std::string &path, int &rejected, int &skipped) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        std::string mnemonic = trim(parts[0]);
        std::string asmText;
        for (size_t i = 4; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        if (excludedFromZ80Manifest(mnemonic, asmText)) {
            skipped++;
            continue;
        }
        std::string last = trim(parts.back());
        std::string label = "manifest '" + trim(raw).substr(0, 160) + "'";
        if (last == "REJECT" || last.rfind("REJECT ", 0) == 0) {
            collect([&] { expectError(asmText, z80ToZ180(last.size() > 7 ? last.substr(7) : ""), label); });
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
    require(checked > 750, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 170, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Same idea as tests/z80_assembler_test.cpp's testOpcodeSpace(), adapted for what the Z180
// actually accepts: no index-register halves, no undocumented SLL, no IN F,(C)/OUT (C),0 (see
// excludedFromZ80Manifest()'s own comment above). Counts which opcode each mnemonic/operand
// combination produces, per opcode page, and checks every page against the subset of the Zilog
// opcode map the Z180 implements: each byte is produced by exactly one combination (or, for the
// bytes those removed undocumented forms used, by none at all).
void testOpcodeSpace() {
    static const char *const regs[] = {"b", "c", "d", "e", "h", "l", "m", "a"};
    static const char *const pairs[] = {"bc", "de", "hl", "sp"};
    static const char *const cond[] = {"nz", "z", "nc", "c", "po", "pe", "p", "m"};
    std::map<std::string, std::vector<int>> pages;
    for (const char *p : {"", "cb", "ed", "dd", "fd", "ddcb", "fdcb"}) pages[p] = std::vector<int>(256, 0);
    auto note = [&](const std::string &text) {
        std::string out = rcc::assembleZ180(text + "\n");
        require(!out.empty(), "'" + text + "' assembled to nothing");
        auto b = [&](size_t i) { return static_cast<uint8_t>(out.at(i)); };
        if (b(0) == 0xCB) {
            pages["cb"][b(1)]++;
        } else if (b(0) == 0xED) {
            pages["ed"][b(1)]++;
        } else if ((b(0) == 0xDD || b(0) == 0xFD) && b(1) == 0xCB) {
            pages[b(0) == 0xDD ? "ddcb" : "fdcb"][b(3)]++;
        } else if (b(0) == 0xDD || b(0) == 0xFD) {
            pages[b(0) == 0xDD ? "dd" : "fd"][b(1)]++;
        } else {
            pages[""][b(0)]++;
        }
    };
    const std::vector<std::string> implied = {
        "nop", "halt", "di",  "ei",   "daa",  "cpl",  "ccf",  "scf",  "rlca", "rrca", "rla",  "rra",  "exx",
        "ret", "neg",  "reti", "retn", "rld", "rrd",  "ldi",  "ldir", "ldd",  "lddr", "cpi",  "cpir", "cpd",
        "cpdr", "ini", "inir", "ind",  "indr", "outi", "otir", "outd", "otdr", "ex de, hl", "ex af, af'",
        "ex [sp], hl", "ld sp, hl", "jp [hl]", "ld a, i", "ld a, r", "ld i, a", "ld r, a", "im 0", "im 1", "im 2",
        "ld a, [bc]", "ld a, [de]", "ld [bc], a", "ld [de], a", "ld a, [0]", "ld [0], a", "ld hl, [0]",
        "ld [0], hl", "jp 0", "call 0", "in a, [0]", "out [0], a", "lab: jr lab", "lab: djnz lab"};
    for (const auto &t : implied) note(t);
    const char *alu[] = {"add a,", "adc a,", "sub", "sbc a,", "and", "xor", "or", "cp"};
    // No "sll" here (index 6 is never used as a shift op below - see the `d != 6` guard): the
    // Z180 doesn't implement the Z80's undocumented SLL.
    const char *rot[] = {"rlc", "rrc", "rl", "rr", "sla", "sra", "sll", "srl"};
    for (int d = 0; d < 8; d++) {
        for (int s = 0; s < 8; s++) {
            if (d != 6 || s != 6) note(std::string("ld ") + regs[d] + ", " + regs[s]);
        }
        note(std::string("ld ") + regs[d] + ", 0");
        note(std::string("inc ") + regs[d]);
        note(std::string("dec ") + regs[d]);
        note(std::string(alu[d]) + " 0");
        for (int r = 0; r < 8; r++) {
            note(std::string(alu[d]) + " " + regs[r]);
            if (d != 6) note(std::string(rot[d]) + " " + regs[r]);
            note("bit " + std::to_string(d) + ", " + regs[r]);
            note("res " + std::to_string(d) + ", " + regs[r]);
            note("set " + std::to_string(d) + ", " + regs[r]);
        }
        note(std::string("jp ") + cond[d] + ", 0");
        note(std::string("call ") + cond[d] + ", 0");
        note(std::string("ret ") + cond[d]);
        note("rst " + std::to_string(8 * d));
        if (d < 4) note(std::string("lab: jr ") + cond[d] + ", lab");
        if (d != 6) {
            note(std::string("in ") + regs[d] + ", [c]");
            note(std::string("out [c], ") + regs[d]);
        }
    }
    for (int i = 0; i < 4; i++) {
        note(std::string("ld ") + pairs[i] + ", 0");
        note(std::string("inc ") + pairs[i]);
        note(std::string("dec ") + pairs[i]);
        note(std::string("add hl, ") + pairs[i]);
        note(std::string("adc hl, ") + pairs[i]);
        note(std::string("sbc hl, ") + pairs[i]);
        if (i != 2) {
            note(std::string("ld ") + pairs[i] + ", [0]");
            note(std::string("ld [0], ") + pairs[i]);
        }
        const char *qq[] = {"bc", "de", "hl", "af"};
        note(std::string("push ") + qq[i]);
        note(std::string("pop ") + qq[i]);
    }
    for (const std::string x : {"ix", "iy"}) {
        for (const std::string &t : {"ld " + x + ", 0", "ld " + x + ", [0]", "ld [0], " + x, "inc " + x, "dec " + x,
                                    "push " + x, "pop " + x, "ex [sp], " + x, "ld sp, " + x, "jp [" + x + "]",
                                    "add " + x + ", bc", "add " + x + ", de", "add " + x + ", " + x, "add " + x + ", sp",
                                    "inc [" + x + "+0]", "dec [" + x + "+0]", "ld [" + x + "+0], 0"}) {
            note(t);
        }
        // No index-register-half sweep here (unlike tests/z80_assembler_test.cpp's own
        // testOpcodeSpace()): ixh/ixl/iyh/iyl don't exist on the Z180 (asR8() rejects them
        // outright). Only the plain-register (IX+d)/(IY+d) forms remain, each still exactly once.
        for (int r = 0; r < 8; r++) {
            if (r == 6) continue;
            note(std::string("ld ") + regs[r] + ", [" + x + "+0]");
            note("ld [" + x + "+0], " + std::string(regs[r]));
        }
        for (int o = 0; o < 8; o++) {
            note(std::string(alu[o]) + " [" + x + "+0]");
            if (o != 6) note(std::string(rot[o]) + " [" + x + "+0]");  // o==6 is "sll", absent on the Z180
            for (const char *op : {"bit", "res", "set"}) note(std::string(op) + " " + std::to_string(o) + ", [" + x + "+0]");
        }
    }

    // Unprefixed: everything but the four prefix bytes, each exactly once.
    for (int b = 0; b < 256; b++) {
        bool prefix = b == 0xCB || b == 0xDD || b == 0xED || b == 0xFD;
        require(pages[""][b] == (prefix ? 0 : 1), "unprefixed opcode " + hex(std::string(1, static_cast<char>(b))) +
                                                      "produced " + std::to_string(pages[""][b]) + " times");
    }
    // CB: every byte but the SLL block (0x30-0x37) exactly once; SLL is never reached.
    for (int b = 0; b < 256; b++) {
        bool isSll = b >= 0x30 && b <= 0x37;
        require(pages["cb"][b] == (isSll ? 0 : 1), "CB opcode " + std::to_string(b));
    }
    // ED: the inherited Z80 subset only (IN0/OUT0/TST/TSTIO/SLP/MLT/OTIM*/OTDM* aren't swept here
    // - testZ180Extensions() below checks those directly); no IN F,(C)/OUT (C),0 (0x70/0x71).
    std::vector<int> ed(256, 0);
    for (int r : {0, 1, 2, 3, 4, 5, 7}) {
        ed[0x40 | r << 3] = 1;
        ed[0x41 | r << 3] = 1;
    }
    for (int i = 0; i < 4; i++) {
        ed[0x42 | i << 4] = 1;
        ed[0x4A | i << 4] = 1;
        if (i != 2) {
            ed[0x43 | i << 4] = 1;
            ed[0x4B | i << 4] = 1;
        }
    }
    for (int b : {0x44, 0x45, 0x4D, 0x46, 0x56, 0x5E, 0x47, 0x4F, 0x57, 0x5F, 0x67, 0x6F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA8,
                  0xA9, 0xAA, 0xAB, 0xB0, 0xB1, 0xB2, 0xB3, 0xB8, 0xB9, 0xBA, 0xBB}) {
        ed[b] = 1;
    }
    int edCount = 0;
    for (int b = 0; b < 256; b++) {
        require(pages["ed"][b] == ed[b], "ED opcode " + std::to_string(b) + " produced " + std::to_string(pages["ed"][b]) +
                                             " times, expected " + std::to_string(ed[b]));
        edCount += ed[b];
    }
    require(edCount == 56, "ED opcode count " + std::to_string(edCount));
    // DD/FD: the HL instructions with IX/IY, minus the half-register forms the Z80 test counts.
    for (const char *page : {"dd", "fd"}) {
        int count = 0;
        for (int b = 0; b < 256; b++) {
            require(pages[page][b] <= 1, std::string(page) + " opcode " + std::to_string(b) + " produced twice");
            count += pages[page][b];
        }
        // 14 16-bit/control forms + 3 INC/DEC/LD (IX+d) + 7+7 LD r,(IX+d)/(IX+d),r + 8 ALU (IX+d).
        // No half-register terms (tests/z80_assembler_test.cpp's own count adds 24+2+4+16 more
        // for those) - ixh/ixl/iyh/iyl don't exist on the Z180.
        require(count == 14 + 3 + 14 + 8, std::string(page) + " opcode count " + std::to_string(count));
        for (int b = 0; b < 256; b++) {
            // 0x36 is SLL (IX+d)/(IY+d) ((b & 7) == 6 like every other row here, but the Z180
            // doesn't implement SLL at all - see the `o != 6` guard above).
            bool expectOne = (b & 7) == 6 && b != 0x36;
            require(pages[std::string(page) + "cb"][b] == (expectOne ? 1 : 0),
                    std::string(page) + " CB opcode " + std::to_string(b));
        }
    }
}

void testCodegenSequences() {
    // Z180Codegen.cpp's entry sequence, genFunction() prologue/epilogue and a frame access -
    // identical bytes to the Z80 backend's own testCodegenSequences(), since Z180Codegen.cpp's
    // generate()/genFunction() is the same code.
    expectBytes("org 0x8000\n_start: ld sp, 65280\ncall func\nld hl, [ac]\nhalt: jp halt\n"
                "func: push ix\nld ix, 0\nadd ix, sp\ndec sp\npush ix\npop hl\nld de, 65535\nadd hl, de\n"
                "ld a, m\ninc sp\npop ix\nret\nac: db 0, 0\n",
                {0x31, 0x00, 0xFF, 0xCD, 0x0C, 0x80, 0x2A, 0x21, 0x80, 0xC3, 0x09, 0x80, 0xDD, 0xE5, 0xDD, 0x21,
                 0x00, 0x00, 0xDD, 0x39, 0x3B, 0xDD, 0xE5, 0xE1, 0x11, 0xFF, 0xFF, 0x19, 0x7E, 0x33, 0xDD, 0xE1,
                 0xC9, 0x00, 0x00},
                "entry sequence, prologue and epilogue");
    expectBytes("ld hl, [wa0]\nld de, [wb0]\nadc hl, de\nld [wa0], hl\nld a, [wa0+1]\nrl a\nld [wa0+1], a\n"
                "wa0: db 0, 0\nwb0: db 0, 0\n",
                {0x2A, 0x14, 0x00, 0xED, 0x5B, 0x16, 0x00, 0xED, 0x5A, 0x22, 0x14, 0x00, 0x3A, 0x15, 0x00, 0xCB,
                 0x17, 0x32, 0x15, 0x00, 0x00, 0x00, 0x00, 0x00},
                "wide add's carry chain and a byte rotate");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleZ180Object("jp ext\nld hl, local\nlocal: call local\nld a, [ext+3]\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "jp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "ld hl, local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "call local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "ext", "ld a, [ext+3] relocation");
    require(static_cast<uint8_t>(obj.textBytes[10]) == 3 && obj.textBytes[11] == 0, "ext+3 keeps its addend");
    for (const auto &r : obj.relocations) require(r.type == rcc::kZ180RelocAbs16, "relocation kind");

    rcc::ObjectFile pairs = rcc::assembleZ180Object("ld bc, [ext+2]\nld [ext], ix\nld iy, ext+4\nlab: jr lab\n");
    require(pairs.relocations.size() == 3, "ED/DD/FD-prefixed 16-bit operands are relocated");
    require(pairs.relocations[0].offset == 2 && pairs.relocations[1].offset == 6 && pairs.relocations[2].offset == 10,
            "prefixed operand offsets");
    require(static_cast<uint8_t>(pairs.textBytes[2]) == 2 && static_cast<uint8_t>(pairs.textBytes[10]) == 4,
            "prefixed operands keep their addends");
    require(static_cast<uint8_t>(pairs.textBytes[13]) == 0xFE, "a jr to a local label needs no relocation");

    auto object = [](const std::string &text) { return [text] { rcc::assembleZ180Object(text); }; };
    expectError(object("ld a, ext\n"), "'ld': a relocatable address doesn't fit in a byte", "ld a, external");
    expectError(object("lab: out [lab], a\n"), "'out': the port number must be a constant, not an address",
                "relocatable port");
    expectError(object("rst ext\n"), "'rst': the restart address must be a constant", "relocatable rst");
    expectError(object("lab: in0 a, [lab]\n"), "'in0': the port number must be a constant, not an address",
                "relocatable in0 port");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    push sp\n__asmline 0\n",
                "line 42: asm { ... }: 'push' has no form with these operands (valid: bc, de, hl, af, ix, iy) in "
                "'push sp'",
                "error inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nhalt\n", {0x00, 0x76}, "__asmline emits no bytes");
}

// The Z180's own 13 mnemonics (Zilog/Hitachi HD64180/Z8018x User Manual): byte-exact checks for
// every form, from the opcode table this backend was built against (see
// Z180Assembler.cpp's `implied` map comment and encodeInstr()'s in0/out0/tst/tstio/mlt block).
// Correction versus the task's own starting table: OTIMR and OTDM's opcodes were swapped there -
// OTIM=0x83, OTDM=0x8B, OTIMR=0x93, OTDMR=0x9B is what GNU binutils' z80-dis.c (its opc_ed table,
// the `cism` entry) and the bit-field formula it implements (bit 0 selects in/out, bit 3
// selects increment/decrement, bit 4 adds repeat) actually encode.
void testZ180Extensions() {
    static const std::pair<const char *, uint8_t> regs[] = {{"b", 0}, {"c", 1}, {"d", 2}, {"e", 3},
                                                              {"h", 4}, {"l", 5}, {"a", 7}};
    for (const auto &[name, code] : regs) {
        expectBytes(std::string("in0 ") + name + ", [9]\n", {0xED, static_cast<uint8_t>(0x00 | (code << 3)), 0x09},
                    std::string("in0 ") + name + ",[n]");
        expectBytes(std::string("out0 [9], ") + name + "\n", {0xED, static_cast<uint8_t>(0x01 | (code << 3)), 0x09},
                    std::string("out0 [n],") + name);
        expectBytes(std::string("tst ") + name + "\n", {0xED, static_cast<uint8_t>(0x04 | (code << 3))},
                    std::string("tst ") + name);
    }
    expectBytes("tst [hl]\n", {0xED, 0x34}, "tst [hl]");
    expectBytes("tst m\n", {0xED, 0x34}, "tst m (hl synonym)");
    expectBytes("tst 0x55\n", {0xED, 0x64, 0x55}, "tst n");
    expectBytes("tstio 0xAA\n", {0xED, 0x74, 0xAA}, "tstio n");
    expectBytes("slp\n", {0xED, 0x76}, "slp");
    expectBytes("mlt bc\n", {0xED, 0x4C}, "mlt bc");
    expectBytes("mlt de\n", {0xED, 0x5C}, "mlt de");
    expectBytes("mlt hl\n", {0xED, 0x6C}, "mlt hl");
    expectBytes("mlt sp\n", {0xED, 0x7C}, "mlt sp");
    expectBytes("otim\n", {0xED, 0x83}, "otim");
    expectBytes("otdm\n", {0xED, 0x8B}, "otdm");
    expectBytes("otimr\n", {0xED, 0x93}, "otimr");
    expectBytes("otdmr\n", {0xED, 0x9B}, "otdmr");

    // Operand-shape errors specific to the new mnemonics.
    expectError("in0 m, [9]\n", "'in0' has no form with these operands", "in0 (hl) is rejected - no such form");
    expectError("out0 [9], m\n", "'out0' has no form with these operands", "out0 (hl) is rejected - no such form");
    expectError("tst [ix+1]\n", "'tst' has no form for (ix+d)/(iy+d)", "tst (ix+d) is rejected");
    expectError("tst bc\n", "'bc' is a register", "tst of a 16-bit register is rejected");
    expectError("mlt a\n", "'mlt' has no form with these operands", "mlt of an 8-bit register is rejected");
}

// Z280/eZ80 additions the Z180 doesn't implement, and the Z80's own undocumented opcodes, none of
// which exist on real Z180 silicon (see Z180Assembler.cpp's foreignMnemonics()/asR8() comments).
void testZ180Rejections() {
    for (const char *m : {"lea", "pea", "stmix", "rsmix", "multu", "divu", "ldw", "exts", "ldctl"}) {
        expectError(std::string(m) + "\n", "belongs to a later Zilog processor (Z280/eZ80)",
                    std::string("'") + m + "' is rejected");
    }
    expectError("mov a, b\n", "it's an Intel 8080 mnemonic", "8080 mnemonic is rejected");
    expectError("rim\n", "it exists only on the 8085", "8085 mnemonic is rejected");
    expectError("sll b\n", "the Z180 doesn't implement any of those", "undocumented SLL is rejected");
    expectError("ld a, ixh\n", "doesn't exist on the Z180", "index-register half ixh is rejected");
    expectError("ld ixl, 5\n", "doesn't exist on the Z180", "index-register half ixl is rejected");
    expectError("ld a, iyh\n", "doesn't exist on the Z180", "index-register half iyh is rejected");
    expectError("inc iyl\n", "doesn't exist on the Z180", "index-register half iyl is rejected");
    expectError("in f, [c]\n", "has no form with these operands", "undocumented IN F,(C) is rejected");
    expectError("out [c], 0\n", "has no form with these operands", "undocumented OUT (C),0 is rejected");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/z80.txt";
    try {
        int rejected = 0;
        int skipped = 0;
        int n = testManifest(manifest, rejected, skipped);
        testOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        testZ180Extensions();
        testZ180Rejections();
        std::cout << "z180_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries, " << skipped << " Z80-only entries skipped)\n";
    } catch (const std::exception &e) {
        std::cerr << "z180_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
