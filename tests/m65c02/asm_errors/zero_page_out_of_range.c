// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lda.z' operand 256 isn't a zero-page address (0-255)
// rcc rejects this asm block: A zero-page operand must be 0-255.
int main() {
#if defined(__65C02__)
    asm {
        nop
        lda.z 256
    }
#endif
    return 0;
}
