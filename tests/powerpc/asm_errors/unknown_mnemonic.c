// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an unknown mnemonic.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        frob r3
        nop
    Pdone:
    }
#endif
    return 0;
}
