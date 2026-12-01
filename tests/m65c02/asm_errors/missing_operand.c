// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'lda' needs an operand
// rcc rejects this asm block: LDA needs an operand.
int main() {
#if defined(__65C02__)
    asm {
        lda
    }
#endif
    return 0;
}
