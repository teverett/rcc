// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movff' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'movff 0x20, 0x21'
// rcc rejects this asm block: MOVFF is a PIC18 instruction.
int main() {
#if defined(__PIC16__)
    asm {
        movff 0x20, 0x21
        nop
    }
#endif
    return 0;
}
