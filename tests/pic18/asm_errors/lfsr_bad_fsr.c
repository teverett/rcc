// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lfsr': FSR number 3 must be 0-2
// EXPECT_ERROR_TEXT: in 'lfsr 3, 0'
// rcc rejects this asm block: there are three FSRs, 0-2.
int main() {
#if defined(__PIC18__)
    asm {
        lfsr 3, 0
        nop
    }
#endif
    return 0;
}
