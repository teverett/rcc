// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: fb displacement -200 is out of range (-128..127)
// rcc rejects this asm block: dsp:8[FB] is -128..127.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w [fb-200],r0
        nop
    }
#endif
    return 0;
}
