// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: a mnemonic ARM does not have.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        frob r0, r1
        nop
    }
#endif
    return 0;
}
