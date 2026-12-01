// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: out of short (-128..127) range
// TARGET: 8086
// rcc rejects this asm block (jcxz out of range).
int main() {
#if defined(__8086__)
    asm {
        nop
        jcxz L689
        times (130) db 0
        L689:
    }
#endif
    return 0;
}
