// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'lda'
// TARGET: 8086
// rcc rejects this asm block (lda 6502).
int main() {
#if defined(__8086__)
    asm {
        nop
        lda 0x10
    }
#endif
    return 0;
}
