// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an unknown mnemonic.
int main() {
#if defined(__Z80__)
    asm {
        nop
        frob a
        nop
    }
#endif
    return 0;
}
