// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clrw' belongs to the PIC16
// EXPECT_ERROR_TEXT: in 'clrw'
// rcc rejects this asm block: CLRW is a PIC16 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        clrw
        nop
    }
#endif
    return 0;
}
