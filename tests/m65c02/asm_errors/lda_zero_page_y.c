// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'lda.z' has no zero-page,Y addressing mode
// rcc rejects this asm block: LDA has abs,Y but no zp,Y (only LDX/STX do).
int main() {
#if defined(__65C02__)
    asm {
        lda.z 0x12, y
    }
#endif
    return 0;
}
