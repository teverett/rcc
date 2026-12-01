// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'w'
// EXPECT_ERROR_TEXT: in 'bsf 0x25, w'
// rcc rejects this asm block: a bit number is a number, not a register name.
int main() {
#if defined(__PIC18__)
    asm {
        bsf 0x25, w
        nop
    }
#endif
    return 0;
}
