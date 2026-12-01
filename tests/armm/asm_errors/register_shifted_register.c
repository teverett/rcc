// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: Thumb has no register-shifted register operand
// rcc rejects this asm block: Thumb operand2 shifts only by an immediate.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        add r0, r1, r2, lsl r3
        nop
    }
#endif
    return 0;
}
