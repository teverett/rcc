// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addwf': destination must be 'w' or 'f'
// EXPECT_ERROR_TEXT: in 'addwf 0x25, x'
// rcc rejects this asm block: ADDWF's destination is w/f or 0/1.
int main() {
#if defined(__PIC18__)
    asm {
        addwf 0x25, x
        nop
    }
#endif
    return 0;
}
