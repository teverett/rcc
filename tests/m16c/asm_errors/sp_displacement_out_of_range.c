// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: sp displacement 200 is out of range (-128..127)
// rcc rejects this asm block: dsp:8[SP] is -128..127.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w [sp+200],r0
        nop
    }
#endif
    return 0;
}
