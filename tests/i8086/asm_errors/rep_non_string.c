// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: must be followed by a string instruction
// TARGET: 8086
// rcc rejects this asm block (rep non-string).
int main() {
#if defined(__8086__)
    asm {
        nop
        rep add ax, bx
    }
#endif
    return 0;
}
