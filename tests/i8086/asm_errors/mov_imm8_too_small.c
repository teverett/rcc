// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 8 bits
// TARGET: 8086
// rcc rejects this asm block (mov imm8 too small).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov cl, -129
    }
#endif
    return 0;
}
