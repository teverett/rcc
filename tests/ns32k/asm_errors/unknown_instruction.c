// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'movl.d'
// rcc rejects this asm block: the mnemonic doesn't exist.
int main() {
#if defined(__NS32K__)
    asm {
        nop
        movl.d r0, r1
    }
#endif
    return 0;
}
