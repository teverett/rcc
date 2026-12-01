// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bsf': bit number 8 must be 0-7
// EXPECT_ERROR_TEXT: in 'bsf 0x25, 8'
// rcc rejects this asm block: a bit number is 0-7.
int main() {
#if defined(__PIC18__)
    asm {
        bsf 0x25, 8
        nop
    }
#endif
    return 0;
}
