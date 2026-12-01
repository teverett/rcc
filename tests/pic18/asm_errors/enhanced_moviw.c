// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'moviw' belongs to the PIC16
// EXPECT_ERROR_TEXT: in 'moviw 0'
// rcc rejects this asm block: MOVIW is an enhanced mid-range PIC16 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        moviw 0
        nop
    }
#endif
    return 0;
}
