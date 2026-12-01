// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: frob isn't an 8080 mnemonic.
int main() {
#if defined(__8080__)
    asm {
        nop
        frob a
        nop
    }
#endif
    return 0;
}
