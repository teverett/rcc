// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: '.z' only applies to zero-page direct and indexed operands
// rcc rejects this asm block: The .z suffix only selects zero-page direct/indexed forms.
int main() {
#if defined(__65C02__)
    asm {
        lda.z (0x12)
    }
#endif
    return 0;
}
