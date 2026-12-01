// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lda' isn't a Z80 instruction
// rcc rejects this asm block: a 6502/8080 LDA.
int main() {
#if defined(__Z80__)
    asm {
        nop
        lda 5
        nop
    }
#endif
    return 0;
}
