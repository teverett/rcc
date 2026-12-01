// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 16 bits
// TARGET: 8086
// rcc rejects this asm block (dw too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        dw 0x10000
    }
#endif
    return 0;
}
