// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed memory operands aren't part of this target's dialect
// rcc rejects this asm block: Intel syntax has no brackets.
int main() {
#if defined(__8080__)
    asm {
        nop
        lda [0x1234]
        nop
    }
#endif
    return 0;
}
