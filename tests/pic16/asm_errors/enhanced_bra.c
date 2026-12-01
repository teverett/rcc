// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bra' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'bra 0'
// rcc rejects this asm block: BRA is an enhanced mid-range/PIC18 instruction.
int main() {
#if defined(__PIC16__)
    asm {
        bra 0
        nop
    }
#endif
    return 0;
}
