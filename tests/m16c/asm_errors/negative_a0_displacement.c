// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: a0 displacement -4 is out of range (0..65535)
// rcc rejects this asm block: dsp:8/16[A0] is unsigned.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w [a0-4],r0
        nop
    }
#endif
    return 0;
}
