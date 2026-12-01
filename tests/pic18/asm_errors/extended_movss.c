// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movss' belongs to the PIC18 extended instruction set
// EXPECT_ERROR_TEXT: in 'movss 1, 2'
// rcc rejects this asm block: MOVSS needs XINST = 1.
int main() {
#if defined(__PIC18__)
    asm {
        movss 1, 2
        nop
    }
#endif
    return 0;
}
