#include "codegen/sm83/SM83Assembler.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

std::string bytesOf(std::initializer_list<int> vals) {
    std::string s;
    for (int v : vals) s.push_back(static_cast<char>(static_cast<uint8_t>(v)));
    return s;
}

bool throwsError(const std::string &asmText) {
    try {
        rcc::assembleSM83(asmText);
    } catch (const std::runtime_error &) {
        return true;
    }
    return false;
}

// --- 8-bit register-to-register loads (0x40-0x7F, minus 0x76=HALT) ---------------------

void testLdRR() {
    require(rcc::assembleSM83("ld b, c\n") == bytesOf({0x41}), "ld b,c");
    require(rcc::assembleSM83("ld a, a\n") == bytesOf({0x7F}), "ld a,a");
    require(rcc::assembleSM83("ld l, h\n") == bytesOf({0x6C}), "ld l,h");
}

void testLdRMemHL() {
    require(rcc::assembleSM83("ld a, [hl]\n") == bytesOf({0x7E}), "ld a,[hl]");
    require(rcc::assembleSM83("ld [hl], b\n") == bytesOf({0x70}), "ld [hl],b");
}

void testLdMMSynonym() {
    // `m` is a bracket-free synonym for [hl] in an 8-bit register position.
    require(rcc::assembleSM83("ld a, m\n") == bytesOf({0x7E}), "ld a,m should equal ld a,[hl]");
}

void testHaltIsNotLdMM() {
    require(throwsError("ld m, m\n"), "'ld m,m' (opcode 0x76) must be rejected - that's HALT, not a move");
}

// --- LD r,n / LD [hl],n -----------------------------------------------------------------

void testLdRImmediate() {
    require(rcc::assembleSM83("ld b, 5\n") == bytesOf({0x06, 5}), "ld b,5");
    require(rcc::assembleSM83("ld a, 0xff\n") == bytesOf({0x3E, 0xFF}), "ld a,0xff");
}

void testLdMemHLImmediate() {
    require(rcc::assembleSM83("ld [hl], 42\n") == bytesOf({0x36, 42}), "ld [hl],42");
}

// --- LD A,[BC]/[DE], LD [BC]/[DE],A --------------------------------------------------

void testLdAThroughBcDe() {
    require(rcc::assembleSM83("ld a, [bc]\n") == bytesOf({0x0A}), "ld a,[bc]");
    require(rcc::assembleSM83("ld a, [de]\n") == bytesOf({0x1A}), "ld a,[de]");
    require(rcc::assembleSM83("ld [bc], a\n") == bytesOf({0x02}), "ld [bc],a");
    require(rcc::assembleSM83("ld [de], a\n") == bytesOf({0x12}), "ld [de],a");
}

void testLdThroughBcDeOnlyA() {
    require(throwsError("ld b, [bc]\n"), "'ld' through [bc] only ever loads into a");
}

// --- The SM83-only auto-increment/decrement forms (0x22/0x2A/0x32/0x3A) ----------------

void testLdAutoIncrement() {
    require(rcc::assembleSM83("ld a, [hli]\n") == bytesOf({0x2A}), "ld a,[hli]");
    require(rcc::assembleSM83("ld [hli], a\n") == bytesOf({0x22}), "ld [hli],a");
}

void testLdAutoDecrement() {
    require(rcc::assembleSM83("ld a, [hld]\n") == bytesOf({0x3A}), "ld a,[hld]");
    require(rcc::assembleSM83("ld [hld], a\n") == bytesOf({0x32}), "ld [hld],a");
}

// --- LD A,(nn) / LD (nn),A: the direct unprefixed 3-byte forms (0xFA/0xEA) -------------

void testLdADirectAbsolute() {
    require(rcc::assembleSM83("ld a, [0x1234]\n") == bytesOf({0xFA, 0x34, 0x12}), "ld a,[0x1234]");
    require(rcc::assembleSM83("ld [0x1234], a\n") == bytesOf({0xEA, 0x34, 0x12}), "ld [0x1234],a");
}

void testLdHLDirectAbsoluteDoesNotExist() {
    require(throwsError("lbl: db 1\nld hl, [lbl]\n"),
            "SM83 has no LD HL,(nn) - that opcode slot is the auto-increment form");
    require(throwsError("lbl: db 1\nld [lbl], hl\n"), "SM83 has no LD (nn),HL either");
}

// --- LDH forms (0xF0/0xE0/0xF2/0xE2) ---------------------------------------------------

void testLdhImmediatePort() {
    require(rcc::assembleSM83("ldh a, [0x80]\n") == bytesOf({0xF0, 0x80}), "ldh a,[0x80]");
    require(rcc::assembleSM83("ldh [0x80], a\n") == bytesOf({0xE0, 0x80}), "ldh [0x80],a");
}

void testLdhCPort() {
    require(rcc::assembleSM83("ldh a, [c]\n") == bytesOf({0xF2}), "ldh a,[c]");
    require(rcc::assembleSM83("ldh [c], a\n") == bytesOf({0xE2}), "ldh [c],a");
}

// --- 16-bit loads: LD rr,nn / LD (nn),SP / LD SP,HL / LD HL,SP+-e ----------------------

void testLdRrImmediate() {
    require(rcc::assembleSM83("ld bc, 0x1234\n") == bytesOf({0x01, 0x34, 0x12}), "ld bc,0x1234");
    require(rcc::assembleSM83("ld sp, 0xfffe\n") == bytesOf({0x31, 0xFE, 0xFF}), "ld sp,0xfffe");
}

void testLdAbsoluteSp() {
    require(rcc::assembleSM83("ld [0x8000], sp\n") == bytesOf({0x08, 0x00, 0x80}), "ld [0x8000],sp");
}

void testLdSpFromAbsoluteDoesNotExist() {
    require(throwsError("lbl: dw 0\nld sp, [lbl]\n"), "SM83 has no LD SP,(nn) - store-only");
}

void testLdSpHl() { require(rcc::assembleSM83("ld sp, hl\n") == bytesOf({0xF9}), "ld sp,hl"); }

void testLdHlSpPlusDisp() {
    require(rcc::assembleSM83("ld hl, sp+5\n") == bytesOf({0xF8, 5}), "ld hl,sp+5");
    require(rcc::assembleSM83("ld hl, sp-3\n") == bytesOf({0xF8, 0xFD}), "ld hl,sp-3");
}

// --- PUSH/POP ---------------------------------------------------------------------------

void testPush() {
    require(rcc::assembleSM83("push bc\n") == bytesOf({0xC5}), "push bc");
    require(rcc::assembleSM83("push af\n") == bytesOf({0xF5}), "push af");
}

void testPop() {
    require(rcc::assembleSM83("pop de\n") == bytesOf({0xD1}), "pop de");
    require(rcc::assembleSM83("pop af\n") == bytesOf({0xF1}), "pop af");
}

void testPushPopNoIndexRegisters() {
    require(throwsError("push ix\n"), "SM83 has no IX - 'push ix' must be rejected");
}

// --- INC/DEC ------------------------------------------------------------------------------

void testIncDecR8() {
    require(rcc::assembleSM83("inc b\n") == bytesOf({0x04}), "inc b");
    require(rcc::assembleSM83("dec [hl]\n") == bytesOf({0x35}), "dec [hl]");
}

void testIncDecR16() {
    require(rcc::assembleSM83("inc bc\n") == bytesOf({0x03}), "inc bc");
    require(rcc::assembleSM83("dec sp\n") == bytesOf({0x3B}), "dec sp");
}

// --- 16-bit arithmetic: ADD HL,ss / ADD SP,e --------------------------------------------

void testAddHl() {
    require(rcc::assembleSM83("add hl, bc\n") == bytesOf({0x09}), "add hl,bc");
    require(rcc::assembleSM83("add hl, sp\n") == bytesOf({0x39}), "add hl,sp");
}

void testAddSpDisp() {
    require(rcc::assembleSM83("add sp, 10\n") == bytesOf({0xE8, 10}), "add sp,10");
    require(rcc::assembleSM83("add sp, -2\n") == bytesOf({0xE8, 0xFE}), "add sp,-2");
}

void testNoAdcSbcHl() {
    require(throwsError("adc hl, bc\n"), "SM83 has no ADC HL,ss (that's ED-prefixed on the Z80)");
    require(throwsError("sbc hl, bc\n"), "SM83 has no SBC HL,ss either");
}

// --- 8-bit ALU group ---------------------------------------------------------------------

void testAluWithRegisterAndImmediate() {
    require(rcc::assembleSM83("add a, b\n") == bytesOf({0x80}), "add a,b");
    require(rcc::assembleSM83("sub 5\n") == bytesOf({0xD6, 5}), "sub 5");
}

void testAluWithMemHl() {
    require(rcc::assembleSM83("xor [hl]\n") == bytesOf({0xAE}), "xor [hl]");
    require(rcc::assembleSM83("cp [hl]\n") == bytesOf({0xBE}), "cp [hl]");
}

// --- Accumulator rotates -------------------------------------------------------------------

void testAccumulatorRotates() {
    require(rcc::assembleSM83("rlca\n") == bytesOf({0x07}), "rlca");
    require(rcc::assembleSM83("rrca\n") == bytesOf({0x0F}), "rrca");
    require(rcc::assembleSM83("rla\n") == bytesOf({0x17}), "rla");
    require(rcc::assembleSM83("rra\n") == bytesOf({0x1F}), "rra");
}

// --- CB-prefixed rotate/shift/SWAP group -------------------------------------------------

void testCbRotatesAndShifts() {
    require(rcc::assembleSM83("rlc b\n") == bytesOf({0xCB, 0x00}), "rlc b");
    require(rcc::assembleSM83("srl [hl]\n") == bytesOf({0xCB, 0x3E}), "srl [hl]");
}

void testSwap() {
    // SWAP occupies the Z80's undocumented SLL opcode slot (CB 0x30-0x37) with different
    // semantics - this is the slot test, not a behavioral one (the assembler only encodes).
    require(rcc::assembleSM83("swap a\n") == bytesOf({0xCB, 0x37}), "swap a");
    require(rcc::assembleSM83("swap [hl]\n") == bytesOf({0xCB, 0x36}), "swap [hl]");
}

void testNoSllMnemonic() { require(throwsError("sll a\n"), "SM83 has no SLL - that's Z80's undocumented shift"); }

// --- BIT/SET/RES --------------------------------------------------------------------------

void testBitSetRes() {
    require(rcc::assembleSM83("bit 3, b\n") == bytesOf({0xCB, 0x58}), "bit 3,b");
    require(rcc::assembleSM83("set 7, [hl]\n") == bytesOf({0xCB, 0xFE}), "set 7,[hl]");
    require(rcc::assembleSM83("res 0, a\n") == bytesOf({0xCB, 0x87}), "res 0,a");
}

// --- Control flow: JP/JR/CALL/RET, only the 4 real SM83 conditions ---------------------

void testJpForms() {
    require(rcc::assembleSM83("jp 0x1234\n") == bytesOf({0xC3, 0x34, 0x12}), "jp 0x1234");
    require(rcc::assembleSM83("jp [hl]\n") == bytesOf({0xE9}), "jp [hl]");
}

void testJpConditional() {
    require(rcc::assembleSM83("jp nz, 0x1234\n") == bytesOf({0xC2, 0x34, 0x12}), "jp nz,0x1234");
    require(rcc::assembleSM83("jp c, 0x1234\n") == bytesOf({0xDA, 0x34, 0x12}), "jp c,0x1234");
}

void testNoParityOrSignConditions() {
    require(throwsError("jp po, 0x1234\n"), "SM83's F register has no parity/overflow flag - 'po' must be rejected");
    require(throwsError("ret pe\n"), "'pe' isn't a valid SM83 condition");
    require(throwsError("call p, 0x1234\n"), "'p' isn't a valid SM83 condition");
    require(throwsError("ret m\n"), "'m' isn't a valid SM83 condition");
}

void testCallRet() {
    require(rcc::assembleSM83("call 0x1234\n") == bytesOf({0xCD, 0x34, 0x12}), "call 0x1234");
    require(rcc::assembleSM83("ret\n") == bytesOf({0xC9}), "ret");
    require(rcc::assembleSM83("ret z\n") == bytesOf({0xC8}), "ret z");
}

void testJrForwardAndConditional() {
    std::string bytes = rcc::assembleSM83("jr label\nnop\nlabel:\n");
    require(bytes == bytesOf({0x18, 1, 0x00}), "jr label (forward, +1)");
    require(rcc::assembleSM83("jr nc, label\nlabel:\n") == bytesOf({0x30, 0}), "jr nc,label");
}

void testRst() {
    require(rcc::assembleSM83("rst 0x38\n") == bytesOf({0xFF}), "rst 0x38");
    require(rcc::assembleSM83("rst 0\n") == bytesOf({0xC7}), "rst 0");
}

void testReti() {
    // RETI is a single unprefixed byte on SM83 (0xD9) - the slot Z80's EXX occupies, since SM83
    // has no shadow register set and no ED-prefixed RETI either.
    require(rcc::assembleSM83("reti\n") == bytesOf({0xD9}), "reti");
}

// --- Misc single-byte instructions -------------------------------------------------------

void testNopHaltDiEi() {
    require(rcc::assembleSM83("nop\n") == bytesOf({0x00}), "nop");
    require(rcc::assembleSM83("halt\n") == bytesOf({0x76}), "halt");
    require(rcc::assembleSM83("di\n") == bytesOf({0xF3}), "di");
    require(rcc::assembleSM83("ei\n") == bytesOf({0xFB}), "ei");
}

void testDaaCplScfCcf() {
    require(rcc::assembleSM83("daa\n") == bytesOf({0x27}), "daa");
    require(rcc::assembleSM83("cpl\n") == bytesOf({0x2F}), "cpl");
    require(rcc::assembleSM83("scf\n") == bytesOf({0x37}), "scf");
    require(rcc::assembleSM83("ccf\n") == bytesOf({0x3F}), "ccf");
}

// --- STOP (0x10 followed by a reserved zero byte) ----------------------------------------

void testStop() { require(rcc::assembleSM83("stop\n") == bytesOf({0x10, 0x00}), "stop should assemble to 0x10 0x00"); }

void testNoDjnz() {
    require(throwsError("djnz label\nlabel:\n"), "SM83 has no DJNZ - that opcode slot is STOP");
}

// --- Rejections: things SM83 genuinely doesn't have --------------------------------------

void testNoIndexRegisters() {
    require(throwsError("ld a, [ix+5]\n"), "no IX-relative addressing on SM83");
    require(throwsError("ld iyl, 3\n"), "no index-register halves on SM83");
}

void testNoShadowRegisters() {
    require(throwsError("exx\n"), "SM83 has no shadow register set");
    require(throwsError("ex de, hl\n"), "SM83 has no EX DE,HL");
    require(throwsError("ex af, af'\n"), "SM83 has no EX AF,AF'");
}

void testNoIRRegisters() {
    require(throwsError("ld a, i\n"), "SM83 has no I register");
    require(throwsError("ld r, a\n"), "SM83 has no R register");
}

void testNoIO() {
    require(throwsError("in a, [5]\n"), "SM83 has no I/O ports - no IN");
    require(throwsError("out [5], a\n"), "SM83 has no I/O ports - no OUT");
}

void testNoEdPrefixedBlockOps() {
    require(throwsError("ldir\n"), "SM83 has no ED-prefixed block-transfer group");
    require(throwsError("cpir\n"), "SM83 has no ED-prefixed CPIR");
    require(throwsError("neg\n"), "SM83 has no ED-prefixed NEG");
    require(throwsError("im 1\n"), "SM83 has no ED-prefixed IM");
    require(throwsError("retn\n"), "SM83 has no ED-prefixed RETN (RETI is unprefixed, see testReti)");
}

// --- ram/rambase directives (shared with Z80Assembler's own dialect) --------------------

void testRamDirective() {
    // `rambase` fixes an absolute RAM address only outside object mode - in a relocatable object
    // the linker places RAM (see SM83LinkerFactory.cpp), so a 'ram' label there sits at a
    // zero-based offset instead.
    rcc::ObjectFile obj = rcc::assembleSM83Object("counter: ram 2\n");
    bool found = false;
    for (const auto &sym : obj.symbols) {
        if (sym.name == "counter") {
            found = true;
            require(sym.isData, "a 'ram' label should be a data symbol");
            require(sym.value == 0, "counter should sit at RAM offset 0 in object mode");
        }
    }
    require(found, "counter symbol should exist");
}

void testRamSizeAccumulates() {
    rcc::ObjectFile obj = rcc::assembleSM83Object("cell1: ram 2\ncell2: ram 3\n");
    require(obj.dataSize == 5, "two 'ram' labels should reserve 2+3=5 bytes of data space");
}

// --- Object-mode relocation / plain-mode undefined-symbol behavior ----------------------

void testObjectModeUndefinedSymbolBecomesRelocation() {
    rcc::ObjectFile obj = rcc::assembleSM83Object("call fn_other\n");
    require(obj.machineType == rcc::kSM83CoffMachine, "object's machineType should be kSM83CoffMachine");
    bool foundReloc = false;
    for (const auto &reloc : obj.relocations) {
        if (reloc.symbolName == "fn_other") {
            foundReloc = true;
            require(reloc.type == rcc::kSM83RelocAbs16, "relocation type should be kSM83RelocAbs16");
        }
    }
    require(foundReloc, "referencing an undefined symbol in object mode should produce a relocation for it");
}

void testPlainModeUndefinedSymbolThrows() {
    require(throwsError("call fn_other\n"), "assembleSM83 should reject an undefined symbol");
}

}  // namespace

int main() {
    try {
        testLdRR();
        testLdRMemHL();
        testLdMMSynonym();
        testHaltIsNotLdMM();
        testLdRImmediate();
        testLdMemHLImmediate();
        testLdAThroughBcDe();
        testLdThroughBcDeOnlyA();
        testLdAutoIncrement();
        testLdAutoDecrement();
        testLdADirectAbsolute();
        testLdHLDirectAbsoluteDoesNotExist();
        testLdhImmediatePort();
        testLdhCPort();
        testLdRrImmediate();
        testLdAbsoluteSp();
        testLdSpFromAbsoluteDoesNotExist();
        testLdSpHl();
        testLdHlSpPlusDisp();
        testPush();
        testPop();
        testPushPopNoIndexRegisters();
        testIncDecR8();
        testIncDecR16();
        testAddHl();
        testAddSpDisp();
        testNoAdcSbcHl();
        testAluWithRegisterAndImmediate();
        testAluWithMemHl();
        testAccumulatorRotates();
        testCbRotatesAndShifts();
        testSwap();
        testNoSllMnemonic();
        testBitSetRes();
        testJpForms();
        testJpConditional();
        testNoParityOrSignConditions();
        testCallRet();
        testJrForwardAndConditional();
        testRst();
        testReti();
        testNopHaltDiEi();
        testDaaCplScfCcf();
        testStop();
        testNoDjnz();
        testNoIndexRegisters();
        testNoShadowRegisters();
        testNoIRRegisters();
        testNoIO();
        testNoEdPrefixedBlockOps();
        testRamDirective();
        testRamSizeAccumulates();
        testObjectModeUndefinedSymbolBecomesRelocation();
        testPlainModeUndefinedSymbolThrows();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
