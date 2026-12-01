// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'stz' has no immediate addressing mode
// rcc rejects this asm block: STZ stores zero; it has no immediate form.
int main() {
#if defined(__65C02__)
    asm {
        nop
        stzi 5
    }
#endif
    return 0;
}
