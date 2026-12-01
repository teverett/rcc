// EXPECT_ERROR_LINE: 11
// EXPECT_ERROR: out of short (-128..127) range
// TARGET: 8086
// rcc rejects this asm block (loop out of range).
int main() {
#if defined(__8086__)
    asm {
        nop
        L688:
        times (200) db 0
        loop L688
    }
#endif
    return 0;
}
