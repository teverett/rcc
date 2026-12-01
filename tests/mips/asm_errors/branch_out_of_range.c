// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'beq' target out of 16-bit branch range
// rcc rejects this asm block: a branch target more than 128 KB away.
int x;
int main() {
#if defined(__R10000__)
    asm {
        beq t0,t1,far
        nop
        org 0x80050000
far:
        nop
    }
#endif
    return 0;
}
