// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an unknown mnemonic.
int main() {
#if defined(__alpha__)
    asm {
        nop
        frob t0,t1,t2
        nop
    }
#endif
    return 0;
}
