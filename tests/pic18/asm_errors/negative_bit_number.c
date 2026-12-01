// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bcf': bit number -1 must be 0-7
// EXPECT_ERROR_TEXT: in 'bcf 0x25, -1'
// rcc rejects this asm block: a bit number is 0-7.
int main() {
#if defined(__PIC18__)
    asm {
        bcf 0x25, -1
        nop
    }
#endif
    return 0;
}
