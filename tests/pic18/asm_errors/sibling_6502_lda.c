// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'lda'
// EXPECT_ERROR_TEXT: in 'lda 0x20'
// rcc rejects this asm block: LDA is a 6502 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        lda 0x20
        nop
    }
#endif
    return 0;
}
