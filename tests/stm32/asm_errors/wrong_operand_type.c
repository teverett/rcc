// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'sdiv' operand 3 must be a core register (r0-r15), not '5'
// rcc rejects this asm block: SDIV takes registers only, no immediate.
int main() {
#if defined(__STM32__)
    asm {
        sdiv r0, r1, 5
    }
#endif
    return 0;
}
