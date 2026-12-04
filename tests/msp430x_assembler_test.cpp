#include "codegen/msp430x/Msp430xAssembler.h"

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

int checked = 0;

// The little-endian 16-bit words of an image, as space-separated 4-digit hex.
std::string wordsOf(const std::string &image) {
    std::string bytes = image;
    if (bytes.size() % 2) bytes.push_back('\0');
    std::ostringstream out;
    for (size_t i = 0; i < bytes.size(); i += 2) {
        unsigned w = static_cast<unsigned char>(bytes[i]) | (static_cast<unsigned char>(bytes[i + 1]) << 8);
        if (i) out << " ";
        out << std::hex << std::uppercase;
        out.width(4);
        out.fill('0');
        out << w;
    }
    return out.str();
}

void expectWords(const std::string &asmText, const std::string &want, const std::string &label) {
    checked++;
    std::string got = wordsOf(rcc::assembleMsp430x(asmText));
    require(got == want, label + ": got '" + got + "', expected '" + want + "' (asm: " + asmText + ")");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    checked++;
    try {
        rcc::assembleMsp430x(asmText);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// --- Core Format I (double-operand), every opcode, representative addressing modes ---------
void testCoreDoubleOperand() {
    expectWords("org 0\nmov r5,r4\n", "4504", "mov reg,reg");
    expectWords("org 0\nmov.b r5,r4\n", "4544", "mov.b reg,reg");
    expectWords("org 0\nadd r5,r4\n", "5504", "add reg,reg");
    expectWords("org 0\naddc r5,r4\n", "6504", "addc reg,reg");
    expectWords("org 0\nsubc r5,r4\n", "7504", "subc reg,reg");
    expectWords("org 0\nsub r5,r4\n", "8504", "sub reg,reg");
    expectWords("org 0\ncmp r5,r4\n", "9504", "cmp reg,reg");
    expectWords("org 0\ndadd r5,r4\n", "A504", "dadd reg,reg");
    expectWords("org 0\nbit r5,r4\n", "B504", "bit reg,reg");
    expectWords("org 0\nbic r5,r4\n", "C504", "bic reg,reg");
    expectWords("org 0\nbis r5,r4\n", "D504", "bis reg,reg");
    expectWords("org 0\nxor r5,r4\n", "E504", "xor reg,reg");
    expectWords("org 0\nand r5,r4\n", "F504", "and reg,reg");
    // Immediate source (#N) - extra word.
    expectWords("org 0\nmov #1234h,r4\n", "4034 1234", "mov imm,reg");
    // Indirect / autoincrement source.
    expectWords("org 0\nmov @r5,r4\n", "4524", "mov indirect,reg");
    expectWords("org 0\nmov @r5+,r4\n", "4534", "mov autoinc,reg");
    // Indexed source and destination.
    expectWords("org 0\nmov 4(r5),r4\n", "4514 0004", "mov indexed-src,reg");
    expectWords("org 0\nmov r4,4(r5)\n", "4485 0004", "mov reg,indexed-dst");
    // Absolute source/destination.
    expectWords("org 0\nmov &1000h,r4\n", "4214 1000", "mov absolute,reg");
    expectWords("org 0\nmov r4,&1000h\n", "4482 1000", "mov reg,absolute");
    // Symbolic (PC-relative) source.
    expectWords("org 0\nL: mov L,r4\n", "4014 FFFC", "mov symbolic,reg");
}

// --- Core Format II (single-operand) --------------------------------------------------------
void testCoreSingleOperand() {
    expectWords("org 0\nrrc r5\n", "1005", "rrc reg");
    expectWords("org 0\nrrc.b r5\n", "1045", "rrc.b reg");
    expectWords("org 0\nswpb r5\n", "1085", "swpb reg");
    expectWords("org 0\nrra r5\n", "1105", "rra reg");
    expectWords("org 0\nrra.b r5\n", "1145", "rra.b reg");
    expectWords("org 0\nsxt r5\n", "1185", "sxt reg");
    expectWords("org 0\npush r5\n", "1205", "push reg");
    expectWords("org 0\npush.b r5\n", "1245", "push.b reg");
    expectWords("org 0\npush #1234h\n", "1230 1234", "push imm");
    expectWords("org 0\ncall r5\n", "1285", "call reg");
    expectWords("org 0\ncall #1000h\n", "12B0 1000", "call imm");
    expectWords("org 0\nreti\n", "1300", "reti");
    expectError("org 0\nswpb.b r5\n", "no byte", "swpb.b rejected");
}

// --- Core Format III (jump) -----------------------------------------------------------------
void testJumps() {
    expectWords("org 0\nL: jmp L\n", "3FFF", "jmp self");
    expectWords("org 0\njmp L\nL:\n", "3C00", "jmp forward (offset 0)");
    expectWords("org 0\nL: jeq L\n", "27FF", "jeq self");
    expectWords("org 0\nL: jz L\n", "27FF", "jz==jeq alias");
    expectWords("org 0\nL: jne L\n", "23FF", "jne self");
    expectWords("org 0\nL: jnc L\n", "2BFF", "jnc self");
    expectWords("org 0\nL: jc L\n", "2FFF", "jc self");
    expectWords("org 0\nL: jn L\n", "33FF", "jn self");
    expectWords("org 0\nL: jge L\n", "37FF", "jge self");
    expectWords("org 0\nL: jl L\n", "3BFF", "jl self");
    std::string far = "org 0\njmp Lfar\n";
    for (int i = 0; i < 600; i++) far += "nop\n";
    far += "Lfar:\n";
    expectError(far, "out of range", "jmp target out of +-511-word range");
}

// --- Core emulated instructions --------------------------------------------------------------
void testEmulated() {
    expectWords("org 0\nclr r4\n", "4304", "clr reg");
    expectWords("org 0\ntst r4\n", "9304", "tst reg");
    expectWords("org 0\ndec r4\n", "8314", "dec reg");
    expectWords("org 0\ndecd r4\n", "8324", "decd reg");
    expectWords("org 0\ninc r4\n", "5314", "inc reg");
    expectWords("org 0\nincd r4\n", "5324", "incd reg");
    expectWords("org 0\ninv r4\n", "E334", "inv reg");
    expectWords("org 0\nadc r4\n", "6304", "adc reg");
    expectWords("org 0\ndadc r4\n", "A304", "dadc reg");
    expectWords("org 0\nsbc r4\n", "7304", "sbc reg");
    expectWords("org 0\npop r4\n", "4134", "pop reg");
    expectWords("org 0\nret\n", "4130", "ret");
    expectWords("org 0\nnop\n", "4303", "nop");
    expectWords("org 0\nclrc\n", "C312", "clrc");
    expectWords("org 0\nclrn\n", "C222", "clrn");
    expectWords("org 0\nclrz\n", "C322", "clrz");
    expectWords("org 0\nsetc\n", "D312", "setc");
    expectWords("org 0\nsetn\n", "D222", "setn");
    expectWords("org 0\nsetz\n", "D322", "setz");
    expectWords("org 0\ndint\n", "C232", "dint");
    expectWords("org 0\neint\n", "D232", "eint");
    expectWords("org 0\nrla r4\n", "5404", "rla reg");
    expectWords("org 0\nrlc r4\n", "6404", "rlc reg");
    expectWords("org 0\nbr r4\n", "4400", "br reg");
    expectWords("org 0\nbr #1000h\n", "4030 1000", "br imm");
    expectError("org 0\nrla.a r4\n", "no .A form", "rla.a rejected");
}

// --- MSP430X extended double-operand ("x") ---------------------------------------------------
void testExtendedDoubleOperand() {
    // Register-register: AL=1,BW=0 for .W; AL=0,BW=1 for .A; AL=1,BW=1 for .B.
    expectWords("org 0\nmovx.w r5,r4\n", "1840 4504", "movx.w reg,reg");
    expectWords("org 0\nmovx.a r5,r4\n", "1800 4544", "movx.a reg,reg");
    expectWords("org 0\nmovx.b r5,r4\n", "1840 4544", "movx.b reg,reg");
    expectWords("org 0\naddx.a r5,r4\n", "1800 5544", "addx.a reg,reg");
    expectWords("org 0\nandx.a r5,r4\n", "1800 F544", "andx.a reg,reg");
    // Immediate .A (not register-register, so the non-register-mode extension word carries
    // the source's own bits19:16 at bits10:7).
    expectWords("org 0\nmovx.a #12345h,r4\n", "1880 4074 2345", "movx.a imm20,reg");
    // Absolute destination .A: destination's bits19:16 at the extension word's bits3:0.
    expectWords("org 0\nmovx.a r4,&23456h\n", "1802 44C2 3456", "movx.a reg,abs20");
}

// --- MSP430X extended single-operand ("x") ----------------------------------------------------
void testExtendedSingleOperand() {
    expectWords("org 0\nrrcx.a r5\n", "1800 1045", "rrcx.a reg");
    expectWords("org 0\nrrux.a r5\n", "1900 1045", "rrux.a reg (ZC set)");
    expectWords("org 0\nrrax.a r5\n", "1800 1145", "rrax.a reg");
    // SWPBX/SXTX have no `.B` form at all but DO have `.A` (TI's own documented exception -
    // see Msp430xAssembler.cpp's own emitExtendedSingleOp()).
    expectWords("org 0\nswpbx.a r5\n", "1800 10C5", "swpbx.a reg");
    expectWords("org 0\nsxtx.a r5\n", "1800 11C5", "sxtx.a reg");
    expectWords("org 0\npushx.a r5\n", "1800 1245", "pushx.a reg");
    expectError("org 0\nswpbx.b r5\n", "no byte", "swpbx.b rejected");
}

// --- MSP430X extended emulated ("x") -----------------------------------------------------------
void testExtendedEmulated() {
    expectWords("org 0\nclrx.a r4\n", "1800 4344", "clrx.a reg");
    expectWords("org 0\ndecx.a r4\n", "1800 8354", "decx.a reg");
    expectWords("org 0\nincx.a r4\n", "1800 5354", "incx.a reg");
    expectWords("org 0\ntstx.a r4\n", "1800 9344", "tstx.a reg");
    expectWords("org 0\nrlax.a r4\n", "1800 5444", "rlax.a reg");
    expectWords("org 0\nrlcx.a r4\n", "1800 6444", "rlcx.a reg");
}

// --- MSP430X address instructions -------------------------------------------------------------
void testAddressInstructions() {
    expectWords("org 0\nmova r5,r4\n", "05C4", "mova reg,reg");
    expectWords("org 0\nmova @r5,r4\n", "0504", "mova @reg,reg");
    expectWords("org 0\nmova @r5+,r4\n", "0514", "mova @reg+,reg");
    expectWords("org 0\nmova #12345h,r4\n", "0184 2345", "mova imm20,reg");
    expectWords("org 0\nmova &23456h,r4\n", "0224 3456", "mova abs20,reg");
    expectWords("org 0\nmova r4,&23456h\n", "0462 3456", "mova reg,abs20");
    expectWords("org 0\ncmpa r5,r4\n", "05D4", "cmpa reg,reg");
    expectWords("org 0\ncmpa #12345h,r4\n", "0194 2345", "cmpa imm20,reg");
    expectWords("org 0\nadda r5,r4\n", "05E4", "adda reg,reg");
    expectWords("org 0\nsuba r5,r4\n", "05F4", "suba reg,reg");
    expectWords("org 0\nreta\n", "0110", "reta");
    expectWords("org 0\ncalla r5\n", "1345", "calla reg");
    expectWords("org 0\ncalla @r5\n", "1365", "calla @reg");
    expectWords("org 0\nclra r4\n", "4304", "clra reg");
    expectWords("org 0\ntsta r4\n", "0094 0000", "tsta reg");
    expectWords("org 0\nincda r4\n", "00A4 0002", "incda reg");
    expectWords("org 0\ndecda r4\n", "00B4 0002", "decda reg");
    expectWords("org 0\nrrcm.a #2,r4\n", "0444", "rrcm.a #2,reg");
    expectWords("org 0\nrram.a #1,r4\n", "0144", "rram.a #1,reg");
    expectWords("org 0\nrlam.a #3,r4\n", "0A44", "rlam.a #3,reg");
    expectWords("org 0\nrrum.a #4,r4\n", "0F44", "rrum.a #4,reg");
    expectWords("org 0\npushm.a #2,r5\n", "1415", "pushm.a #2,reg");
    expectWords("org 0\npushm #2,r5\n", "1515", "pushm #2,reg (default .W)");
    expectWords("org 0\npopm.a #2,r5\n", "1615", "popm.a #2,reg");
    expectWords("org 0\nbra #1000h\n", "0080 1000", "bra imm");
}

// --- RPT prefix ---------------------------------------------------------------------------------
void testRpt() {
    expectWords("org 0\nrpt #4\nrlax.a r4\n", "1803 5444", "rpt #4 before rlax.a");
    expectWords("org 0\nrpt r5\nrlax.a r4\n", "1885 5444", "rpt r5 before rlax.a");
    expectError("org 0\nrpt #4\nmovx.a r4,4(r5)\n", "register-direct", "rpt before non-register-mode instr");
}

// --- Errors / unknown instructions --------------------------------------------------------------
void testErrors() {
    expectError("org 0\nfrobnicate r4\n", "unknown instruction", "unknown mnemonic");
    expectError("org 0\nmov r4,#5\n", "destination", "immediate destination rejected");
    expectError("org 0\nmov r4,@r5\n", "destination", "indirect destination rejected");
    expectError("org 0\nmovx.q r4,r5\n", "unknown size suffix", "bad suffix rejected");
}

void testForwardReferencesAndData() {
    expectWords("org 0\ndw 1,2,0ABCDh\n", "0001 0002 ABCD", "dw literals");
    expectWords("org 0\ndb 1,2,255\neven\n", "0201 00FF", "db + even padding");
    expectWords("org 0\nx = 42\nmov #x,r4\n", "4034 002A", "equate");
}

void testObjectRelocations() {
    // `ext` is undefined (an external reference: a relocation naming it directly); `fn` is a
    // label defined in this same object (a base-shift relocation named ".." - see
    // Msp430xAssembler.cpp's own emitAbsWord16()).
    rcc::ObjectFile obj = rcc::assembleMsp430xObject("org 0\nmov #ext,r4\ncall #fn\nfn:\n");
    require(obj.relocations.size() == 2, "expected 2 relocations, got " + std::to_string(obj.relocations.size()));
    bool sawExt = false, sawLocal = false;
    for (const auto &r : obj.relocations) {
        if (r.symbolName == "ext") sawExt = true;
        if (r.symbolName == "..") sawLocal = true;
    }
    require(sawExt && sawLocal, "expected relocations naming 'ext' and '..'");
}

void testDebugMap() {
    std::string map = rcc::assembleMsp430xDebugMap(
        "org 4096\nfn_main: __line 3\nmov #0,r4\n__line 4\nret\ng_x: dw 0\n", "a.c",
        {{"fn_main", true}, {"g_x", false}});
    require(map == "FILE 1 a.c\nSYM 4096 main FUNC\nSYM 4102 x DATA\nLINE 4096 1 3\nLINE 4100 1 4\n",
            "debug map:\n" + map);
}

}  // namespace

int main() {
    try {
        testCoreDoubleOperand();
        testCoreSingleOperand();
        testJumps();
        testEmulated();
        testExtendedDoubleOperand();
        testExtendedSingleOperand();
        testExtendedEmulated();
        testAddressInstructions();
        testRpt();
        testErrors();
        testForwardReferencesAndData();
        testObjectRelocations();
        testDebugMap();
        std::cout << "msp430x_assembler_test: " << checked << " checks passed\n";
    } catch (const std::exception &e) {
        std::cerr << "msp430x_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
