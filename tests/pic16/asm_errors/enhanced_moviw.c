// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'moviw' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'moviw 0'
// rcc rejects this asm block: MOVIW is an enhanced mid-range (PIC16F1xxx) instruction.
int main() {
#if defined(__PIC16__)
    asm {
        moviw 0
        nop
    }
#endif
    return 0;
}
