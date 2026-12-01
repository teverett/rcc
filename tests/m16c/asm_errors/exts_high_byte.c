// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'exts.b' takes r0l, r1l or a memory operand
// rcc rejects this asm block: EXTS.B can't extend R0H.
int main() {
#if defined(__M16C__)
    asm {
        nop
        exts.b r0h
        nop
    }
#endif
    return 0;
}
