// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: frob isn't a Thumb mnemonic.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        frob r0
        nop
    }
#endif
    return 0;
}
