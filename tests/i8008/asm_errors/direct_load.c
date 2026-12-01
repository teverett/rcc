// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lda' takes 0 operand(s), not 1
// rcc rejects this asm block: 8080 LDA addr; the 8008 has no direct addressing (classic LDA is 'load D from A').
int main() {
#if defined(__8008__)
    asm {
        hlt
        lda 0x100
        hlt
    }
#endif
    return 0;
}
