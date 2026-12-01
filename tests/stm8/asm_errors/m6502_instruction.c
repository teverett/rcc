// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lda'
// rcc rejects this asm block: a 6502 load.
int main() {
#if defined(__STM8__)
    asm {
        nop
        lda #$10
        nop
    }
#endif
    return 0;
}
