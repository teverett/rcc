// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 80386-or-later instruction
// TARGET: 8086
// rcc rejects this asm block (cpuid 80486+).
int main() {
#if defined(__8086__)
    asm {
        nop
        cpuid
    }
#endif
    return 0;
}
