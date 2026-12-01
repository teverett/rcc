// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lda'
// rcc rejects this asm block: a 6502 instruction.
int main() {
#if defined(__M16C__)
    asm {
        nop
        lda 5
        nop
    }
#endif
    return 0;
}
