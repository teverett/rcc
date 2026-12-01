// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an unknown mnemonic.
int x;
int main() {
#if defined(__R10000__)
    asm {
        frob t0
        nop
    }
#endif
    return 0;
}
