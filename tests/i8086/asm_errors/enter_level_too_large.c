// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: nesting level must be 0..31
// TARGET: i286
// rcc rejects this asm block (enter level too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        enter 4, 32
    }
#endif
    return 0;
}
