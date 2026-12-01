// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 80386-or-later instruction
// TARGET: 8086
// rcc rejects this asm block (bt 80386).
int main() {
#if defined(__8086__)
    asm {
        nop
        bt ax, 3
    }
#endif
    return 0;
}
