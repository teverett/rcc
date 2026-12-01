// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rts.w' takes no size suffix
// rcc rejects this asm block: RTS has no size.
int main() {
#if defined(__M16C__)
    asm {
        nop
        rts.w
        nop
    }
#endif
    return 0;
}
