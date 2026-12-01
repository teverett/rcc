// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addwf': destination must be 'w' or 'f'
// EXPECT_ERROR_TEXT: in 'addwf 0x25, 2'
// rcc rejects this asm block: ADDWF's destination is a single bit.
int main() {
#if defined(__PIC18__)
    asm {
        addwf 0x25, 2
        nop
    }
#endif
    return 0;
}
