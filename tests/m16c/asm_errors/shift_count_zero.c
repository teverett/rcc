// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: shift count 0 is out of range
// rcc rejects this asm block: a quick shift is 1..8 or -1..-8.
int main() {
#if defined(__M16C__)
    asm {
        nop
        shl.w 0,r0
        nop
    }
#endif
    return 0;
}
