// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'frob'
// EXPECT_ERROR_TEXT: in 'frob a'
// rcc rejects this asm block: frob isn't an MCS-51 mnemonic.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        frob a
        nop
    }
#endif
    return 0;
}
