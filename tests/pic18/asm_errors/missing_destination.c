// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addwf' needs 2 to 3 operands
// EXPECT_ERROR_TEXT: in 'addwf 0x25'
// rcc rejects this asm block: ADDWF needs its destination.
int main() {
#if defined(__PIC18__)
    asm {
        addwf 0x25
        nop
    }
#endif
    return 0;
}
