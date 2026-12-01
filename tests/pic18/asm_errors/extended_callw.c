// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'callw' belongs to the PIC18 extended instruction set
// EXPECT_ERROR_TEXT: in 'callw'
// rcc rejects this asm block: CALLW needs XINST = 1.
int main() {
#if defined(__PIC18__)
    asm {
        callw
        nop
    }
#endif
    return 0;
}
