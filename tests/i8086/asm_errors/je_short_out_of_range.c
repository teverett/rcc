// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: out of short (-128..127) range
// TARGET: 8086
// rcc rejects this asm block (je short out of range).
int main() {
#if defined(__8086__)
    asm {
        nop
        je short L690
        times (128) db 0
        L690:
    }
#endif
    return 0;
}
