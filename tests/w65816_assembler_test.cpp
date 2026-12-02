#include "codegen/w65816/W65816Assembler.h"

#include <cstdint>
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

void expectBytes(const std::string &asmText, const std::vector<uint8_t> &bs, const std::string &label) {
    std::string got = rcc::assembleW65816(asmText);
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
    expectError([&] { rcc::assembleW65816(asmText); }, needle, label);
}

// --- Full opcode-space coverage ----------------------------------------------------------------
//
// Every one of the WDC 65C816's 256 opcodes is defined (unlike 6502/65C02, there are no
// reserved/undefined slots), so this sweep asserts the strongest possible completeness property:
// every byte value 0-255 is produced by exactly one (mnemonic, addressing-mode shape) pair drawn
// from this backend's own full instruction set, taken from the WDC datasheet's opcode matrix.
//
// REP/SEP are swept separately (see testRepSep()) rather than through this generic shapes table:
// their single addressing mode (a bare 8-bit mask, no `i`/`i8` suffix) doesn't fit the same
// reusable "one shape per mode" label every other mnemonic shares, since encodeRepSep() never
// consults the `.z`/`.l` suffix flags splitMnemonic() otherwise attaches - a mnemonic whose
// encodeInstr() path ignores those flags (REP/SEP, BRK/COP/WDM, MVN/MVP) can't safely reuse a
// shared shape table the way every mode-table-driven mnemonic here does, since `rep.z`/`rep.l`
// would otherwise both still parse down to the exact same one encoding and double-count it.
void testOpcodeSpace() {
    std::vector<std::string> mnemonics = {
        "ora", "and", "eor", "adc", "sta", "lda", "cmp", "sbc", "asl", "rol", "lsr", "ror", "inc", "dec", "ldx",
        "ldy", "stx", "sty", "stz", "cpx", "cpy", "bit", "tsb", "trb", "jmp", "jsr", "jml", "jsl", "bpl", "bmi",
        "bvc", "bvs", "bra", "bcc", "bcs", "bne", "beq", "brl", "per", "php", "clc", "plp", "sec", "rti", "pha",
        "cli", "phy", "rts", "pla", "sei", "ply", "dey", "txa", "tya", "txs", "tay", "tax", "clv", "tsx", "iny",
        "dex", "wai", "cld", "phx", "stp", "inx", "nop", "sed", "plx", "phd", "tcs", "pld", "phk", "tcd", "rtl",
        "tdc", "phb", "txy", "plb", "tyx", "tsc", "xba", "xce", "brk", "cop", "wdm", "pea", "pei", "mvn", "mvp",
    };
    require(mnemonics.size() == 90, "mnemonic sweep list size");

    const std::vector<std::pair<std::string, std::string>> shapes = {
        {"", ""},
        // `i8` is intentionally not swept here: real 65816 hardware gives an instruction's 8-bit
        // and 16-bit immediate form the exact same opcode (see opcodeTable()'s own comment on
        // why Imm8 mirrors Imm16), so sweeping both `i` and `i8` would count that one opcode
        // slot twice. testAddressingModes()/testRepSep() check `i8`'s own byte-exact encoding
        // directly instead.
        {"i", " 0x1234"},
        {".z", " 0x12"},
        {".z", " 0x12, x"},
        {".z", " 0x12, y"},
        {"", " 0x1234"},
        {"", " 0x1234, x"},
        {"", " 0x1234, y"},
        {".l", " 0x7e1234"},
        {".l", " 0x7e1234, x"},
        // These four also cover jmp/jsr/jml's absolute-sized (a)/(a,x)/[a] indirect modes: which
        // mode a paren/bracket operand means depends only on the mnemonic (data op vs.
        // jmp/jsr/jml), never on the address value's own magnitude, so one small value (fitting
        // a direct-page byte too) tests both without a separate large-address shape duplicating
        // the exact same mode for those three mnemonics.
        {"", " (0x12)"},
        {"", " (0x12+x)"},
        {"", " (0x12), y"},
        {"", " [0x12]"},
        {"", " [0x12], y"},
        {"", " 0x12, s"},
        {"", " (0x12+s), y"},
        {"", " 0x01, 0x00"},  // mvn/mvp's own two-literal-bank-byte shape
    };

    std::vector<int> producedBy(256, 0);
    for (const auto &m : mnemonics) {
        for (const auto &[suffix, operand] : shapes) {
            if ((m == "brk" || m == "cop" || m == "wdm") && !operand.empty()) continue;  // tested with a
                                                                                          // signature byte below
            // jml/jsl have no "near" (16-bit) form, so a plain bare operand already resolves to
            // their one AbsLong opcode (see encodeInstr()'s own comment) - without this
            // exclusion the explicit `.l` shape would assemble to that same opcode a second time.
            if ((m == "jml" || m == "jsl") && suffix == ".l" && operand == " 0x7e1234") continue;
            std::string text = "org 0x1200\n" + m + suffix + operand + "\n";
            std::string out;
            try {
                out = rcc::assembleW65816(text);
            } catch (const std::runtime_error &) {
                continue;
            }
            require(!out.empty(), "'" + m + suffix + operand + "' assembled to nothing");
            producedBy[static_cast<uint8_t>(out[0])]++;
        }
    }
    // REP/SEP (0xC2/0xE2) are swept separately (testRepSep()) but still occupy real opcode slots.
    producedBy[0xC2]++;
    producedBy[0xE2]++;

    int defined = 0;
    for (int op = 0; op < 256; op++) {
        std::string code = hex(std::string(1, static_cast<char>(op)));
        require(producedBy[op] == 1, "opcode " + code + " produced " + std::to_string(producedBy[op]) + " times");
        defined++;
    }
    require(defined == 256, "every one of the 65816's 256 opcodes must be accounted for");
}

void testRepSep() {
    expectBytes("rep 0x30\n", {0xC2, 0x30}, "rep");
    expectBytes("sep 0x20\n", {0xE2, 0x20}, "sep");
    expectError("rep 0x1234, x\n", "needs exactly one operand", "rep rejects an indexed operand");
    expectError("rep (0x10)\n", "needs exactly one operand", "rep rejects a parenthesized operand");
}

// Rejects the Rockwell-only 65C02 bit instructions (RMB/SMB/BBR/BBS), which the 65816 doesn't
// carry forward from the 65C02 (see W65816Assembler.h's own header comment) - the one real
// "doesn't carry over" case the skill's checklist calls out; every other 65C02 mnemonic (BRA,
// PHX/PHY/PLX/PLY, STZ, TSB/TRB, BIT #imm, WAI, STP) is still part of the 65816.
void test65C02QuirksRejected() {
    for (const char *m : {"rmb0", "rmb7", "smb3", "bbr0", "bbs5"}) {
        expectError(std::string(m) + " 0x10\n", "unknown instruction '" + std::string(m) + "'",
                    std::string(m) + " isn't part of the 65816");
    }
}

// Byte-exact checks, operand bytes included (testOpcodeSpace() above only checks the opcode
// byte), across every addressing mode this backend adds beyond the 65C02 dialect, plus the
// carried-over modes' own operand encoding (now a true 16-bit immediate, not split hi/lo).
void testAddressingModes() {
    // 16-bit immediate: one instruction, two bytes, little-endian - unlike M65C02Assembler.h's
    // split `i`/`i_hi` convention.
    expectBytes("ldai 0x1234\n", {0xA9, 0x34, 0x12}, "16-bit immediate");
    expectBytes("ldai8 0x42\n", {0xA9, 0x42}, "8-bit immediate (same opcode, one operand byte)");
    expectBytes("ldxi 0xBEEF\n", {0xA2, 0xEF, 0xBE}, "ldx 16-bit immediate");
    expectError("ldxi8 0x100\n", "doesn't fit in a byte", "ldx 8-bit immediate range check");

    // Direct page, plain/X/Y.
    expectBytes("lda.z 0x10\n", {0xA5, 0x10}, "direct page");
    expectBytes("lda.z 0x10, x\n", {0xB5, 0x10}, "direct page,X");
    expectBytes("ldx.z 0x10, y\n", {0xB6, 0x10}, "direct page,Y");

    // Absolute, plain/X/Y.
    expectBytes("lda 0x1234\n", {0xAD, 0x34, 0x12}, "absolute");
    expectBytes("lda 0x1234, x\n", {0xBD, 0x34, 0x12}, "absolute,X");
    expectBytes("lda 0x1234, y\n", {0xB9, 0x34, 0x12}, "absolute,Y");

    // Absolute long, plain/X - the 24-bit addressing mode, little-endian including the bank
    // byte, crossing a bank boundary cleanly (see testBankBoundary() below for the dedicated
    // boundary-crossing check).
    expectBytes("lda.l 0x7e1234\n", {0xAF, 0x34, 0x12, 0x7E}, "absolute long");
    expectBytes("lda.l 0x7e1234, x\n", {0xBF, 0x34, 0x12, 0x7E}, "absolute long,X");
    expectBytes("jml 0x7e8000\n", {0x5C, 0x00, 0x80, 0x7E}, "jml absolute long");
    expectBytes("jsl 0x7e8000\n", {0x22, 0x00, 0x80, 0x7E}, "jsl absolute long");

    // Direct-page indirect, plain/(d,X)/(d),Y.
    expectBytes("lda (0x10)\n", {0xB2, 0x10}, "(direct page)");
    expectBytes("lda (0x10+x)\n", {0xA1, 0x10}, "(direct page,X)");
    expectBytes("lda (0x10), y\n", {0xB1, 0x10}, "(direct page),Y");

    // Direct-page indirect long, plain/Y - this dialect's one use of `[...]`.
    expectBytes("lda [0x10]\n", {0xA7, 0x10}, "[direct page]");
    expectBytes("lda [0x10], y\n", {0xB7, 0x10}, "[direct page],Y");

    // Absolute indirect/indexed-indirect (jmp) and indexed-indirect (jsr).
    expectBytes("jmp (0x1234)\n", {0x6C, 0x34, 0x12}, "(absolute)");
    expectBytes("jmp (0x1234+x)\n", {0x7C, 0x34, 0x12}, "(absolute,X)");
    expectBytes("jsr (0x1234+x)\n", {0xFC, 0x34, 0x12}, "jsr (absolute,X)");
    expectError("jsr (0x1234)\n", "has no (absolute) addressing mode", "jsr has no plain indirect form");

    // Absolute indirect long (jml only).
    expectBytes("jml [0x1234]\n", {0xDC, 0x34, 0x12}, "[absolute] (jml)");

    // Stack-relative, plain and indirect-indexed-Y.
    expectBytes("lda 3, s\n", {0xA3, 0x03}, "stack-relative");
    expectBytes("lda (3+s), y\n", {0xB3, 0x03}, "(stack-relative),Y");

    // PEA/PEI/PER/BRL.
    expectBytes("pea 0x1234\n", {0xF4, 0x34, 0x12}, "pea");
    expectBytes("pei (0x10)\n", {0xD4, 0x10}, "pei");
    expectBytes("org 0x1000\nper target\ntarget:\n", {0x62, 0x00, 0x00}, "per to the very next byte");
    expectBytes("org 0x1000\nbrl target\ntarget:\n", {0x82, 0x00, 0x00}, "brl to the very next byte");
    expectBytes("org 0x1000\nbrl target\nnop\nnop\ntarget:\n", {0x82, 0x02, 0x00, 0xEA, 0xEA}, "brl forward");

    // Block move: destination bank, source bank, in that encoded order.
    expectBytes("mvn 1, 0\n", {0x54, 0x01, 0x00}, "mvn");
    expectBytes("mvp 0, 1\n", {0x44, 0x00, 0x01}, "mvp");

    // BRK/COP/WDM with and without their optional signature byte.
    expectBytes("brk\n", {0x00, 0x00}, "brk with no operand");
    expectBytes("brk 0x7f\n", {0x00, 0x7F}, "brk with a signature byte");
    expectBytes("cop 0x12\n", {0x02, 0x12}, "cop with a signature byte");
    expectBytes("wdm 0x34\n", {0x42, 0x34}, "wdm with a signature byte");

    // XCE/XBA/REP/SEP native-mode-entry idiom (W65816LinkerFactory.cpp's own entry sequence).
    expectBytes("clc\nxce\nrep 0x30\n", {0x18, 0xFB, 0xC2, 0x30}, "native-mode entry idiom");
}

// 24-bit absolute-long addressing crosses a $xxFFFF/$(xx+1)0000 bank boundary with no special
// encoding - bytes are just the 24-bit value's own little-endian halves, carrying normally.
void testBankBoundary() {
    expectBytes("lda.l 0x00FFFF\n", {0xAF, 0xFF, 0xFF, 0x00}, "absolute long just below a bank boundary");
    expectBytes("lda.l 0x010000\n", {0xAF, 0x00, 0x00, 0x01}, "absolute long just past a bank boundary");
    expectBytes("lda.l 0x7DFFFF\n", {0xAF, 0xFF, 0xFF, 0x7D}, "absolute long at the top of LoROM bank $7D");
    expectBytes("lda.l 0x7E0000\n", {0xAF, 0x00, 0x00, 0x7E}, "absolute long at the base of LoROM/WRAM bank $7E");
    expectError("lda.l 0x1000000\n", "doesn't fit in 24 bits", "absolute long overflow is rejected");
}

void testObjectRelocations() {
    rcc::ObjectFile obj = rcc::assembleW65816Object("jmp ext\nlda local\nlocal: jsr local\nlda ext+3\n");
    require(obj.relocations.size() == 4, "expected four relocations, got " + std::to_string(obj.relocations.size()));
    require(obj.relocations[0].offset == 1 && obj.relocations[0].symbolName == "ext", "jmp ext relocation");
    require(obj.relocations[1].offset == 4 && obj.relocations[1].symbolName == "..", "lda local relocation");
    require(obj.relocations[2].offset == 7 && obj.relocations[2].symbolName == "..", "jsr local relocation");
    require(obj.relocations[3].offset == 10 && obj.relocations[3].symbolName == "ext", "lda ext+3 relocation");
    require(static_cast<uint8_t>(obj.textBytes[10]) == 3 && obj.textBytes[11] == 0, "ext+3 keeps its addend");
    for (const auto &r : obj.relocations) require(r.type == rcc::kW65816RelocAbs16, "relocation kind");

    // A relocatable 16-bit immediate is one instruction, one relocation - unlike M65C02's split
    // hi/lo immediates, which need two.
    rcc::ObjectFile imm = rcc::assembleW65816Object("L: ldai L\nldai ext+5\n");
    require(imm.relocations.size() == 2, "two 16-bit-immediate relocations");
    require(imm.relocations[0].offset == 1 && imm.relocations[0].symbolName == "L" &&
                imm.relocations[0].type == rcc::kW65816RelocAbs16,
            "ldai L relocation");
    require(imm.relocations[1].offset == 4 && imm.relocations[1].symbolName == "ext" &&
                static_cast<uint8_t>(imm.textBytes[4]) == 5,
            "ldai ext+5 relocation keeps its addend");

    rcc::ObjectFile diff = rcc::assembleW65816Object("a1: nop\na2: nop\nlda a2-a1\nldai a2-a1\nbeq a1\n");
    require(diff.relocations.empty(), "the difference of two labels is a constant, a branch is position-independent");

    rcc::ObjectFile dp = rcc::assembleW65816Object("ac = 2\nlda.z ac\nlda (ac), y\n");
    require(dp.relocations.empty(), "equates are constants");

    auto object = [](const std::string &text) { return [text] { rcc::assembleW65816Object(text); }; };
    expectError(object("lda.z ext\n"), "must be a constant direct-page address", "direct-page external");
    expectError(object("L: lda (L), y\n"), "must be a constant direct-page address", "direct-page local label");
    expectError(object("beq ext\n"), "target must be a label in this same object", "branch to an external");
    expectError(object("brl ext\n"), "target must be a label in this same object", "brl to an external");
    expectError(object("lda.l ext\n"), "must be a constant 24-bit address", "absolute-long external isn't relocatable");
    expectError(object("lda 0-ext\n"), "external symbol 'ext' can't be subtracted", "subtracted external");
    expectError(object("lda e1+e2\n"), "only one external symbol", "two externals");
    expectError(object("L: lda L+L\n"), "can't patch", "a local address counted twice");
    expectError(object("L: jmp ext+L\n"), "adds a local address to external symbol 'ext'", "local plus external");
}

// `rambase`/`ram`: a second, byte-free location counter for WRAM reservations (see
// W65816Assembler.h's own comment and Z80Assembler.cpp's identical pair).
void testRamReservations() {
    expectBytes("rambase 0x10\nptr: ram 2\nac: ram 2\nnop\nlda ptr\nlda ac\n",
                {0xEA, 0xAD, 0x10, 0x00, 0xAD, 0x12, 0x00}, "ram reservations emit no bytes of their own");

    rcc::ObjectFile obj = rcc::assembleW65816Object("ptr: ram 2\nac: ram 4\nnop\n");
    require(obj.dataSize == 6, "total ram size");
    require(obj.textBytes.size() == 1, "ram lines emit no text bytes");
    bool foundPtr = false, foundAc = false;
    for (const auto &s : obj.symbols) {
        if (s.name == "ptr") {
            require(s.isData && s.value == 0, "ptr is a data symbol at ram offset 0");
            foundPtr = true;
        }
        if (s.name == "ac") {
            require(s.isData && s.value == 2, "ac is a data symbol at ram offset 2");
            foundAc = true;
        }
    }
    require(foundPtr && foundAc, "both ram symbols are present");

    expectError([] { rcc::assembleW65816Object("rambase 0x10\nptr: ram 2\n"); },
                "can't be used in a relocatable object", "rambase is rejected in object mode");
    expectError("g1: ram 2\ng2: ram 2\nrambase 0x10\n", "must come before every 'ram' line",
                "rambase after ram is rejected");
    expectError("ram 2\n", "reserves storage for exactly one label", "unlabelled ram is rejected");
}

void testAsmLineMapping() {
    expectError("nop\n__asmline 40\n\n    nop\n    stx 0x1234, x\n__asmline 0\n",
                "line 42: asm { ... }: 'stx' has no absolute,X addressing mode in 'stx 0x1234, x'",
                "error inside a mapped asm block");
    expectError("__asmline 3\njmp away\n__asmline 0\n", "line 3: asm { ... }: undefined symbol 'away' in 'jmp away'",
                "pass-two error inside a mapped asm block");
    expectError("__asmline 5\nfrob 1\n__asmline 0\n", "line 5: asm { ... }: unknown instruction 'frob' in 'frob 1'",
                "unknown mnemonic inside a mapped asm block");
    expectBytes("__asmline 9\nnop\n__asmline 0\nrts\n", {0xEA, 0x60}, "__asmline emits no bytes");
}

}  // namespace

int main() {
    try {
        testOpcodeSpace();
        testRepSep();
        test65C02QuirksRejected();
        testAddressingModes();
        testBankBoundary();
        testObjectRelocations();
        testRamReservations();
        testAsmLineMapping();
        std::cout << "w65816_assembler_test: all checks passed\n";
    } catch (const std::exception &e) {
        std::cerr << "w65816_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
