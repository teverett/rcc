// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: a mnemonic the AVR does not have.
int main() {
#if defined(__AVR__)
    asm {
        nop
        frob r0
        nop
    }
#endif
    return 0;
}
