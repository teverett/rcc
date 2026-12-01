// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'lea' source must be memory
// TARGET: 8086
// rcc rejects this asm block (lea r16,r16).
int main() {
#if defined(__8086__)
    asm {
        nop
        lea ax, bx
    }
#endif
    return 0;
}
