// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 8 bits
// TARGET: 8086
// rcc rejects this asm block (mov imm8 too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov al, 256
    }
#endif
    return 0;
}
