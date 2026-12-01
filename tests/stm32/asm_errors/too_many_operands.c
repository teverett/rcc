// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sdiv' takes 'rd, rn, rm'
// rcc rejects this asm block: sdiv takes at most three registers.
int main() {
#if defined(__STM32__)
    asm {
        nop
        sdiv r0, r1, r2, r3
        nop
    }
#endif
    return 0;
}
