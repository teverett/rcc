#include "codegen/z80/Z80Assembler.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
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
    std::string got = rcc::assembleZ80(asmText);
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
    expectError([&] { rcc::assembleZ80(asmText); }, needle, label);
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

// Every entry of tests/isa/z80.txt: `mnemonic | form | extension | real syntax | example... | bytes`, where the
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
        std::string label = "manifest '" + trim(raw).substr(0, 160) + "'";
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
    require(checked > 850, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected > 180, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Counts which opcode each mnemonic/operand combination produces, per opcode page (unprefixed, CB, ED, DD, FD,
// DD CB, FD CB), and checks every page against the Zilog opcode map: each documented opcode is produced by exactly
// one combination, and nothing produces an opcode the dialect doesn't accept.
void testOpcodeSpace() {
    static const char *const regs[] = {"b", "c", "d", "e", "h", "l", "m", "a"};
    static const char *const pairs[] = {"bc", "de", "hl", "sp"};
    static const char *const cond[] = {"nz", "z", "nc", "c", "po", "pe", "p", "m"};
    std::map<std::string, std::vector<int>> pages;
    for (const char *p : {"", "cb", "ed", "dd", "fd", "ddcb", "fdcb"}) pages[p] = std::vector<int>(256, 0);
    auto note = [&](const std::string &text) {
        std::string out = rcc::assembleZ80(text + "\n");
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
        "ld [0], hl", "jp 0", "call 0", "in a, [0]", "out [0], a", "in f, [c]", "out [c], 0", "lab: jr lab",
        "lab: djnz lab"};
    for (const auto &t : implied) note(t);
    const char *alu[] = {"add a,", "adc a,", "sub", "sbc a,", "and", "xor", "or", "cp"};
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
            note(std::string(rot[d]) + " " + regs[r]);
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
        const std::string halves[] = {x + "h", x + "l"};
        for (int r = 0; r < 8; r++) {
            if (r == 6) continue;
            std::string reg = r == 4 ? halves[0] : r == 5 ? halves[1] : regs[r];
            for (int s = 0; s < 8; s++) {
                if (s == 6 || (r != 4 && r != 5 && s != 4 && s != 5)) continue;
                std::string src = s == 4 ? halves[0] : s == 5 ? halves[1] : regs[s];
                note("ld " + reg + ", " + src);
            }
            note(std::string("ld ") + regs[r] + ", [" + x + "+0]");
            note("ld [" + x + "+0], " + std::string(regs[r]));
        }
        for (int i = 0; i < 2; i++) {
            note("ld " + halves[i] + ", 0");
            note("inc " + halves[i]);
            note("dec " + halves[i]);
        }
        for (int o = 0; o < 8; o++) {
            note(std::string(alu[o]) + " [" + x + "+0]");
            note(std::string(alu[o]) + " " + halves[0]);
            note(std::string(alu[o]) + " " + halves[1]);
            note(std::string(rot[o]) + " [" + x + "+0]");
            for (const char *op : {"bit", "res", "set"}) note(std::string(op) + " " + std::to_string(o) + ", [" + x + "+0]");
        }
    }

    // Unprefixed: everything but the four prefix bytes, each exactly once.
    for (int b = 0; b < 256; b++) {
        bool prefix = b == 0xCB || b == 0xDD || b == 0xED || b == 0xFD;
        require(pages[""][b] == (prefix ? 0 : 1), "unprefixed opcode " + hex(std::string(1, static_cast<char>(b))) +
                                                      "produced " + std::to_string(pages[""][b]) + " times");
    }
    // CB: all 256, SLL (30-37) included.
    for (int b = 0; b < 256; b++) require(pages["cb"][b] == 1, "CB opcode " + std::to_string(b));
    // ED: Zilog's documented set plus IN F,(C) (70) and OUT (C),0 (71); ED 63/6B (LD (nn),HL / LD HL,(nn)) are
    // never produced, since the unprefixed 22/2A encode the same instructions.
    std::vector<int> ed(256, 0);
    for (int r = 0; r < 8; r++) {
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
    require(edCount == 58, "ED opcode count " + std::to_string(edCount));
    // DD/FD: the HL instructions with IX/IY (and their H/L halves), each exactly once.
    for (const char *page : {"dd", "fd"}) {
        int count = 0;
        for (int b = 0; b < 256; b++) {
            require(pages[page][b] <= 1, std::string(page) + " opcode " + std::to_string(b) + " produced twice");
            count += pages[page][b];
        }
        // 14 16-bit/control forms + 3 INC/DEC/LD (IX+d) + 7+7 LD r,(IX+d)/(IX+d),r + 8 ALU (IX+d)
        // + 24 LD with a half + 2 LD half,n + 4 INC/DEC half + 16 ALU half.
        require(count == 14 + 3 + 14 + 8 + 24 + 2 + 4 + 16, std::string(page) + " opcode count " + std::to_string(count));
        for (int b = 0; b < 256; b++) {
            require(pages[std::string(page) + "cb"][b] == ((b & 7) == 6 ? 1 : 0),
                    std::string(page) + " CB opcode " + std::to_string(b));
        }
    }
}

void testCodegenSequences() {
    // Z80Codegen.cpp's entry sequence, genFunction() prologue/epilogue and a frame access.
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
    rcc::ObjectFile obj = rcc::assembleZ80Object("jp ext\nld hl, local\nlocal: call local\nld a, [ext+3]\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "jp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "ld hl, local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "call local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "ext", "ld a, [ext+3] relocation");
    require(static_cast<uint8_t>(obj.textBytes[10]) == 3 && obj.textBytes[11] == 0, "ext+3 keeps its addend");
    for (const auto &r : obj.relocations) require(r.type == rcc::kZ80RelocAbs16, "relocation kind");

    rcc::ObjectFile pairs = rcc::assembleZ80Object("ld bc, [ext+2]\nld [ext], ix\nld iy, ext+4\nlab: jr lab\n");
    require(pairs.relocations.size() == 3, "ED/DD/FD-prefixed 16-bit operands are relocated");
    require(pairs.relocations[0].offset == 2 && pairs.relocations[1].offset == 6 && pairs.relocations[2].offset == 10,
            "prefixed operand offsets");
    require(static_cast<uint8_t>(pairs.textBytes[2]) == 2 && static_cast<uint8_t>(pairs.textBytes[10]) == 4,
            "prefixed operands keep their addends");
    require(static_cast<uint8_t>(pairs.textBytes[13]) == 0xFE, "a jr to a local label needs no relocation");

    rcc::ObjectFile diff = rcc::assembleZ80Object("a1: nop\na2: nop\nld hl, a2-a1\nld a, a2-a1\n");
    require(diff.relocations.empty(), "the difference of two labels is a constant");
    require(static_cast<uint8_t>(diff.textBytes[3]) == 1 && static_cast<uint8_t>(diff.textBytes[6]) == 1,
            "label difference value");

    auto object = [](const std::string &text) { return [text] { rcc::assembleZ80Object(text); }; };
    expectError(object("ld a, ext\n"), "'ld': a relocatable address doesn't fit in a byte", "ld a, external");
    expectError(object("lab: cp lab\n"), "'cp': a relocatable address doesn't fit in a byte", "cp of a local label");
    expectError(object("lab: out [lab], a\n"), "'out': the port number must be a constant, not an address",
                "relocatable port");
    expectError(object("rst ext\n"), "'rst': the restart address must be a constant", "relocatable rst");
    expectError(object("lab: ld a, [ix+lab]\n"), "the index displacement must be a constant", "relocatable displacement");
    expectError(object("lab: db lab\n"), "'db': a relocatable address doesn't fit in a byte", "relocatable db");
    expectError(object("jr ext\n"), "'jr' can't reach external symbol 'ext'", "jr to an external");
    expectError(object("djnz 0x8000\n"), "'djnz' needs a label in this object", "djnz to an absolute address");
    expectError(object("ld hl, 0-ext\n"), "external symbol 'ext' can't be subtracted", "subtracted external");
    expectError(object("ld hl, e1+e2\n"), "only one external symbol", "two externals");
    expectError(object("lab: ld hl, lab+lab\n"), "can't patch", "a local address counted twice");
    expectError(object("lab: jp ext+lab\n"), "adds a local address to external symbol 'ext'", "local plus external");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    push sp\n__asmline 0\n",
                "line 42: asm { ... }: 'push' has no form with these operands (valid: bc, de, hl, af, ix, iy) in "
                "'push sp'",
                "error inside a mapped asm block");
    expectError("__asmline 7\n\nld b, ]\n__asmline 0\n", "line 8: asm { ... }: syntax error",
                "syntax error inside a mapped asm block");
    expectError("__asmline 3\njp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'jp away'",
                "pass-two error inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nhalt\n", {0x00, 0x76}, "__asmline emits no bytes");
    try {
        rcc::assembleZ80("__asmline 7\nnop\n__asmline 0\nfrob\n");
        throw std::runtime_error("unmapped error didn't throw");
    } catch (const std::runtime_error &e) {
        require(std::string(e.what()).find("line ") == std::string::npos, "unmapped line has no source line");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/z80.txt";
    try {
        int rejected = 0;
        int n = testManifest(manifest, rejected);
        testOpcodeSpace();
        testCodegenSequences();
        testObjectRelocations();
        testAsmLineMapping();
        std::cout << "z80_assembler_test: all checks passed (" << n << " manifest entries, " << rejected
                  << " rejected entries)\n";
    } catch (const std::exception &e) {
        std::cerr << "z80_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
