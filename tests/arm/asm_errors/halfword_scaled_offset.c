// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: has no scaled-register offset
// rcc rejects this asm block: halfword loads have no scaled register offset.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldrh r0, [r1+r2 lsl 1]
        nop
    }
#endif
    return 0;
}
