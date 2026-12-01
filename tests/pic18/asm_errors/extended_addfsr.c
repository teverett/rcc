// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addfsr' belongs to the PIC18 extended instruction set
// EXPECT_ERROR_TEXT: in 'addfsr 0, 1'
// rcc rejects this asm block: ADDFSR needs XINST = 1.
int main() {
#if defined(__PIC18__)
    asm {
        addfsr 0, 1
        nop
    }
#endif
    return 0;
}
