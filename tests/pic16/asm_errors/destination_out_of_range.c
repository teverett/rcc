// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: destination must be 'w' or 'f'
// EXPECT_ERROR_TEXT: in 'addwf 0x20, 2'
// rcc rejects this asm block: the destination bit d is only 0/w or 1/f.
int main() {
#if defined(__PIC16__)
    asm {
        addwf 0x20, 2
        nop
    }
#endif
    return 0;
}
