#include "codegen/m6502/M6502Assembler.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

// `ldxi_hi`/`ldyi_hi` are this dialect's `#>label` immediate-high-byte
// loads into X/Y (see M6502Assembler.cpp's own `encodeInstr()` comment),
// added for src/rt/bbc/'s MOS wrappers, which need X/Y loaded with the
// low/high halves of a parameter block's address. `lbl` sits at $0100
// (`org 0x100`), so its high byte is $01.
void testLdxiHiLdyiHiAgainstLabel() {
    std::string asmText =
        "org 0x100\n"
        "lbl: db 0\n"
        "ldxi_hi lbl\n"
        "ldyi_hi lbl\n";
    std::string bytes = rcc::assembleM6502(asmText);

    std::string expected;
    expected.push_back(0x00);                      // lbl's own `db 0` cell
    expected.push_back(static_cast<char>(0xA2));    // LDX #immediate
    expected.push_back(0x01);                       // high byte of $0100
    expected.push_back(static_cast<char>(0xA0));    // LDY #immediate
    expected.push_back(0x01);                       // high byte of $0100
    require(bytes == expected, "ldxi_hi/ldyi_hi against a label didn't encode the expected opcode+high-byte bytes");
}

// Same two mnemonics against a label whose address needs both bytes of
// its high byte nonzero-distinguishable from its low byte, confirming
// the two loads are independent of each other and of `ldai_hi`/`ldai`.
void testLdxiHiLdyiHiDistinctFromLow() {
    std::string asmText =
        "org 0x1234\n"
        "lbl: db 0\n"
        "ldxi lbl\n"
        "ldxi_hi lbl\n"
        "ldyi lbl\n"
        "ldyi_hi lbl\n";
    std::string bytes = rcc::assembleM6502(asmText);

    std::string expected;
    expected.push_back(0x00);                      // lbl's own `db 0` cell
    expected.push_back(static_cast<char>(0xA2));
    expected.push_back(0x34);                       // low byte of $1234
    expected.push_back(static_cast<char>(0xA2));
    expected.push_back(0x12);                       // high byte of $1234
    expected.push_back(static_cast<char>(0xA0));
    expected.push_back(0x34);                       // low byte of $1234
    expected.push_back(static_cast<char>(0xA0));
    expected.push_back(0x12);                       // high byte of $1234
    require(bytes == expected, "ldxi/ldxi_hi/ldyi/ldyi_hi against a label didn't encode the low/high bytes correctly");
}

// Absolute-addressing `ldx`/`ldy` (real opcodes $AE/$AC) - added for src/rt/bbc/'s own
// OSBGET/OSBPUT/OSFIND wrappers, which need a dynamic (not compile-time-known) byte loaded into
// X/Y from a global cell, the one case `ldxi`/`ldyi`'s immediate addressing can't reach. `cell`
// sits at $0300.
void testLdxLdyAbsolute() {
    std::string asmText =
        "org 0x300\n"
        "cell: db 0\n"
        "ldx cell\n"
        "ldy cell\n";
    std::string bytes = rcc::assembleM6502(asmText);

    std::string expected;
    expected.push_back(0x00);                      // cell's own `db 0`
    expected.push_back(static_cast<char>(0xAE));    // LDX absolute
    expected.push_back(0x00);                       // low byte of $0300
    expected.push_back(0x03);                       // high byte of $0300
    expected.push_back(static_cast<char>(0xAC));    // LDY absolute
    expected.push_back(0x00);
    expected.push_back(0x03);
    require(bytes == expected, "ldx/ldy against a label didn't encode the expected opcode+16-bit-address bytes");
}

// Absolute-addressing `sty` (real opcode $8C) - added for src/rt/apple2/'s own a2_pread(), which
// needs to store the result PREAD leaves in Y back into a global cell (`sta`/absolute `ldy` alone
// can't move a value out of Y). `cell` sits at $0300.
void testStyAbsolute() {
    std::string asmText =
        "org 0x300\n"
        "cell: db 0\n"
        "sty cell\n";
    std::string bytes = rcc::assembleM6502(asmText);

    std::string expected;
    expected.push_back(0x00);                      // cell's own `db 0`
    expected.push_back(static_cast<char>(0x8C));    // STY absolute
    expected.push_back(0x00);                       // low byte of $0300
    expected.push_back(0x03);                       // high byte of $0300
    require(bytes == expected, "sty against a label didn't encode the expected opcode+16-bit-address bytes");
}

// Absolute-addressing `stx` (real opcode $8E), used by src/rt/bbc/ to store an OSBYTE result
// returned in X. `cell` sits at $0300.
void testStxAbsolute() {
    std::string asmText =
        "org 0x300\n"
        "cell: db 0\n"
        "stx cell\n"
        "stx 0x1234\n";
    std::string bytes = rcc::assembleM6502(asmText);

    std::string expected;
    expected.push_back(0x00);
    expected.push_back(static_cast<char>(0x8E));
    expected.push_back(0x00);
    expected.push_back(0x03);
    expected.push_back(static_cast<char>(0x8E));
    expected.push_back(0x34);
    expected.push_back(0x12);
    require(bytes == expected, "stx didn't encode the expected opcode+16-bit-address bytes");
}

// In object mode, `stx` against a symbol defined in another object leaves a 16-bit absolute
// relocation on the operand, as `sta` does.
void testStxExternalRelocation() {
    rcc::ObjectFile obj = rcc::assembleM6502Object("org 0\nstx g_other\n");
    require(obj.textBytes.size() == 3 && static_cast<uint8_t>(obj.textBytes[0]) == 0x8E,
            "stx in object mode didn't emit opcode $8E plus a 2-byte operand");
    bool found = false;
    for (const auto &r : obj.relocations) {
        if (r.symbolName == "g_other" && r.offset == 1) found = true;
    }
    require(found, "stx against an external symbol didn't leave a relocation at its operand");
}

// `stx` takes exactly one absolute operand.
void testStxRejectsMissingOperand() {
    bool threw = false;
    try {
        rcc::assembleM6502("org 0x300\nstx\n");
    } catch (const std::exception &e) {
        threw = std::string(e.what()).find("stx") != std::string::npos;
    }
    require(threw, "stx with no operand wasn't rejected with an error naming it");
}

// Every implied-mode opcode added alongside the existing rts/clc/sec/pha/pla/cli/sei set,
// plus the four accumulator-mode shifts, in their real NMOS 6502 encoding order.
void testImpliedOpcodes() {
    std::string asmText =
        "brk\ncld\nclv\ndex\ndey\ninx\niny\nnop\nphp\nplp\nrti\nsed\n"
        "tax\ntay\ntsx\ntxa\ntxs\ntya\nasla\nlsra\nrola\nrora\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    for (uint8_t b : {0x00, 0xD8, 0xB8, 0xCA, 0x88, 0xE8, 0xC8, 0xEA, 0x08, 0x28, 0x40, 0xF8, 0xAA, 0xA8, 0xBA, 0x8A,
                       0x9A, 0x98, 0x0A, 0x4A, 0x2A, 0x6A}) {
        expected.push_back(static_cast<char>(b));
    }
    require(bytes == expected, "one or more implied-mode opcodes didn't encode to their real 6502 byte");
}

// CMP/CPX/CPY/BIT absolute, and their CMP/CPX/CPY immediate counterparts.
void testCompareAndBitOpcodes() {
    std::string asmText =
        "org 0x300\ncell: db 0\ncmp cell\ncpx cell\ncpy cell\nbit cell\ncmpi 5\ncpxi 5\ncpyi 5\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    expected.push_back(0x00);
    for (uint8_t op : {0xCD, 0xEC, 0xCC, 0x2C}) {
        expected.push_back(static_cast<char>(op));
        expected.push_back(0x00);
        expected.push_back(0x03);
    }
    for (uint8_t op : {0xC9, 0xE0, 0xC0}) {
        expected.push_back(static_cast<char>(op));
        expected.push_back(0x05);
    }
    require(bytes == expected, "cmp/cpx/cpy/bit (absolute) or cmpi/cpxi/cpyi (immediate) didn't encode correctly");
}

// Absolute,X / absolute,Y indexing via a bare trailing `x`/`y` operand.
void testAbsoluteIndexed() {
    std::string asmText = "org 0x300\ncell: db 0\nlda cell, x\nsta cell, y\ninc cell, x\nldx cell, y\nldy cell, x\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    expected.push_back(0x00);
    for (uint8_t op : {0xBD, 0x99, 0xFE, 0xBE, 0xBC}) {
        expected.push_back(static_cast<char>(op));
        expected.push_back(0x00);
        expected.push_back(0x03);
    }
    require(bytes == expected, "absolute,X/absolute,Y indexed addressing didn't encode the expected opcodes");
}

// A mnemonic with no absolute,Y form (e.g. INC) rejects a `, y` operand rather than silently
// emitting a wrong opcode.
void testAbsoluteIndexedRejectsUnsupportedCombo() {
    bool threw = false;
    try {
        rcc::assembleM6502("org 0x300\ninc 0x300, y\n");
    } catch (const std::exception &e) {
        threw = std::string(e.what()).find("inc") != std::string::npos;
    }
    require(threw, "'inc addr, y' (no such addressing mode on a real 6502) wasn't rejected");
}

// (zp,X) and (zp),Y indexed addressing for the ALU ops added alongside `ldaind`/`staind`.
void testIndexedIndirectOpcodes() {
    std::string asmText = "oraindx 0x10\nandindy 0x20\nldaindx 0x30\nstaindx 0x40\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    expected.push_back(static_cast<char>(0x01));
    expected.push_back(0x10);
    expected.push_back(static_cast<char>(0x31));
    expected.push_back(0x20);
    expected.push_back(static_cast<char>(0xA1));
    expected.push_back(0x30);
    expected.push_back(static_cast<char>(0x81));
    expected.push_back(0x40);
    require(bytes == expected, "(zp,X)/(zp),Y indexed-addressing opcodes didn't encode correctly");
}

// Zero-page addressing: `ldazp`/`stazp`/etc. emit the 2-byte zero-page form instead of the
// 3-byte absolute form `lda`/`sta` always use.
void testZeroPage() {
    std::string asmText = "ldazp 0x80\nstazp 0x81\ninczp 0x82\nbitzp 0x83\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    for (auto [op, addr] : std::vector<std::pair<uint8_t, uint8_t>>{{0xA5, 0x80}, {0x85, 0x81}, {0xE6, 0x82}, {0x24, 0x83}}) {
        expected.push_back(static_cast<char>(op));
        expected.push_back(static_cast<char>(addr));
    }
    require(bytes == expected, "zero-page mnemonics didn't encode the expected 2-byte opcode+address form");
}

// Zero page,X / zero page,Y via the same trailing `, x`/`, y` operand absolute,X/absolute,Y use.
void testZeroPageIndexed() {
    std::string asmText = "ldazp 0x80, x\nstxzp 0x81, y\nldyzp 0x82, x\n";
    std::string bytes = rcc::assembleM6502(asmText);
    std::string expected;
    for (auto [op, addr] : std::vector<std::pair<uint8_t, uint8_t>>{{0xB5, 0x80}, {0x96, 0x81}, {0xB4, 0x82}}) {
        expected.push_back(static_cast<char>(op));
        expected.push_back(static_cast<char>(addr));
    }
    require(bytes == expected, "zero page,X/zero page,Y didn't encode the expected opcodes");
}

// A zero-page mnemonic rejects an address that doesn't fit in a byte, rather than silently
// truncating it.
void testZeroPageRejectsOutOfRange() {
    bool threw = false;
    try {
        rcc::assembleM6502("ldazp 0x300\n");
    } catch (const std::exception &) {
        threw = true;
    }
    require(threw, "'ldazp' with an out-of-range address wasn't rejected");
}

}  // namespace

int main() {
    try {
        testLdxiHiLdyiHiAgainstLabel();
        testLdxiHiLdyiHiDistinctFromLow();
        testLdxLdyAbsolute();
        testStyAbsolute();
        testStxAbsolute();
        testStxExternalRelocation();
        testStxRejectsMissingOperand();
        testImpliedOpcodes();
        testCompareAndBitOpcodes();
        testAbsoluteIndexed();
        testAbsoluteIndexedRejectsUnsupportedCombo();
        testIndexedIndirectOpcodes();
        testZeroPage();
        testZeroPageIndexed();
        testZeroPageRejectsOutOfRange();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
