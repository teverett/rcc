// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: syntax error
// EXPECT_ERROR_TEXT: in 'lda #5'
// rcc rejects this asm block: a 6502 instruction.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        lda #5
    }
#endif
    return 0;
}
