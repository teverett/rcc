// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: outside the -128..127 range
// EXPECT_ERROR_TEXT: in 'sjmp far'
// rcc rejects this asm block: SJMP's displacement is 8 bits.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        sjmp far
        ds 200
        far: nop
        nop
    }
#endif
    return 0;
}
