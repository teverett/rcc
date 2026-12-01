// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'bis'
// rcc rejects this asm block: an Alpha mnemonic.
int x;
int main() {
#if defined(__R10000__)
    asm {
        bis t0,t1,t2
        nop
    }
#endif
    return 0;
}
