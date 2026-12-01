// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a core register (r0-r15), not 'r16'
// rcc rejects this asm block: a register ARM does not have.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        add r16, r1, r2
        nop
    }
#endif
    return 0;
}
