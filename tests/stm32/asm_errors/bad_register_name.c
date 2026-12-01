// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a core register (r0-r15), not 'r16'
// rcc rejects this asm block: there is no r16.
int main() {
#if defined(__STM32__)
    asm {
        nop
        add r16, r1, r2
        nop
    }
#endif
    return 0;
}
