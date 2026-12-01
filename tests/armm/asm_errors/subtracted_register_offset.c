// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: Thumb has no subtracted register offset
// rcc rejects this asm block: Thumb register offsets are always added.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        ldr r0, [r1-r2]
        nop
    }
#endif
    return 0;
}
