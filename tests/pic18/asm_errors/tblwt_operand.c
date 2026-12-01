// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'tblwt*+' takes no operand
// EXPECT_ERROR_TEXT: in 'tblwt*+ 1'
// rcc rejects this asm block: TBLWT takes no operand.
int main() {
#if defined(__PIC18__)
    asm {
        tblwt*+ 1
        nop
    }
#endif
    return 0;
}
