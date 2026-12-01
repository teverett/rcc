// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: [sp+n] can only be used by mov
// rcc rejects this asm block: only MOV has a dsp:8[SP] form.
int main() {
#if defined(__M16C__)
    asm {
        nop
        add.w [sp+2],r0
        nop
    }
#endif
    return 0;
}
