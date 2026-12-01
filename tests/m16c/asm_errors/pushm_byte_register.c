// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'pushm' takes r0-r3, a0, a1, sb and fb
// rcc rejects this asm block: PUSHM lists 16-bit registers.
int main() {
#if defined(__M16C__)
    asm {
        nop
        pushm r0l
        nop
    }
#endif
    return 0;
}
