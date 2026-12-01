// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'mov'
// rcc rejects this asm block: an x86/ARM mnemonic.
int x;
int main() {
#if defined(__R10000__)
    asm {
        mov t0,t1
        nop
    }
#endif
    return 0;
}
