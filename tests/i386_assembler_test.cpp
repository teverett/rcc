#include "codegen/i386/I386Assembler.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

std::string bytesOf(const std::string &asmText) { return rcc::assembleI386("org 0\n" + asmText); }

/*
 * `mov [label], reg` / `mov reg, [label]` against a direct, no-base-register memory operand has
 * a moffs8/16/32-shortcut path (opcodes A0-A3) that only applies when the register is al/ax/eax
 * - every other register goes through the general ModRM form instead. A real miscompile
 * (confirmed against kunix's own kernel/platform/i386/dev/blkdev.c - see that file's own header
 * comment) showed this shortcut path checking only "is this register index 0" (true for al, ax,
 * AND eax alike) without then sizing its own opcode/prefix off which of the three it actually
 * was - so `mov [g], al` and `mov [g], ax` both silently came out as a full 32-bit `mov
 * [g],eax`, overwriting whatever 2-3 bytes of memory happened to sit right after a narrower `g`.
 * Every test below locks down one of the four shapes (8/16-bit, read/write) the bug could have
 * hit, plus the two non-register-0 ModRM counterparts that were already correct (so a fix here
 * can't accidentally regress those).
 */

// `mov [g], al`: moffs8 shortcut - opcode A2, one byte written, no operand-size prefix.
void testMovMemLabelFromAl() {
    std::string bytes = bytesOf("g: mov [g], al\n");
    std::string expected("\xA2", 1);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov [g], al");
}

// `mov [g], ax`: moffs16 shortcut - 0x66 prefix + opcode A3, two bytes written.
void testMovMemLabelFromAx() {
    std::string bytes = bytesOf("g: mov [g], ax\n");
    std::string expected("\x66\xA3", 2);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov [g], ax");
}

// `mov [g], eax`: moffs32 shortcut - bare opcode A3, four bytes written (the one shape that was
// already correct - the bug was in the other two getting coerced into looking like this one).
void testMovMemLabelFromEax() {
    std::string bytes = bytesOf("g: mov [g], eax\n");
    std::string expected("\xA3", 1);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov [g], eax");
}

// `mov al, [g]`: moffs8 shortcut - opcode A0, one byte read.
void testMovAlFromMemLabel() {
    std::string bytes = bytesOf("g: mov al, [g]\n");
    std::string expected("\xA0", 1);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov al, [g]");
}

// `mov ax, [g]`: moffs16 shortcut - 0x66 prefix + opcode A1, two bytes read.
void testMovAxFromMemLabel() {
    std::string bytes = bytesOf("g: mov ax, [g]\n");
    std::string expected("\x66\xA1", 2);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov ax, [g]");
}

// `mov eax, [g]`: moffs32 shortcut - bare opcode A1, four bytes read.
void testMovEaxFromMemLabel() {
    std::string bytes = bytesOf("g: mov eax, [g]\n");
    std::string expected("\xA1", 1);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov eax, [g]");
}

// A register other than al/ax/eax (e.g. ecx - this dialect's only 8-bit register is al itself,
// per Operand's own is8 comment, so ecx is the simplest other-register case) against a direct
// [label] never qualifies for the moffs shortcut at all, shortcut-eligibility bug or not - this
// always went through the general ModRM form (89 /r), unaffected by the fix above; kept here so
// a future change to the shortcut's own reg==0 check can't silently start misrouting this shape
// instead.
void testMovMemLabelFromEcxUsesModRM() {
    std::string bytes = bytesOf("g: mov [g], ecx\n");
    std::string expected("\x89\x0D", 2);
    expected += '\0';
    expected += '\0';
    expected += '\0';
    expected += '\0';
    require(bytes == expected, "mov [g], ecx");
}

}  // namespace

int main() {
    try {
        testMovMemLabelFromAl();
        testMovMemLabelFromAx();
        testMovMemLabelFromEax();
        testMovAlFromMemLabel();
        testMovAxFromMemLabel();
        testMovEaxFromMemLabel();
        testMovMemLabelFromEcxUsesModRM();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
