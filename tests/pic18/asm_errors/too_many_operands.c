// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addwf' needs 2 to 3 operands
// EXPECT_ERROR_TEXT: in 'addwf 0x25, w, 0, 0'
// rcc rejects this asm block: ADDWF takes at most f, d and a.
int main() {
#if defined(__PIC18__)
    asm {
        addwf 0x25, w, 0, 0
        nop
    }
#endif
    return 0;
}
