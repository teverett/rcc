// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: outside the -128..127 range
// EXPECT_ERROR_TEXT: in 'djnz r7, far'
// rcc rejects this asm block: DJNZ's displacement is 8 bits.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        djnz r7, far
        ds 300
        far: nop
        nop
    }
#endif
    return 0;
}
