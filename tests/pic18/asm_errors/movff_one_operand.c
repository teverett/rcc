// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movff' needs exactly 2 operand(s)
// EXPECT_ERROR_TEXT: in 'movff 0x20'
// rcc rejects this asm block: MOVFF needs a source and a destination.
int main() {
#if defined(__PIC18__)
    asm {
        movff 0x20
        nop
    }
#endif
    return 0;
}
