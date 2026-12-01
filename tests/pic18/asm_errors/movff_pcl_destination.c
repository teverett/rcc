// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movff': 0xFF9 (PCL/TOSU/TOSH/TOSL) can't be MOVFF's destination
// EXPECT_ERROR_TEXT: in 'movff 0x20, 0xff9'
// rcc rejects this asm block: MOVFF can't write PCL (DS39500A, MOVFF).
int main() {
#if defined(__PIC18__)
    asm {
        movff 0x20, 0xff9
        nop
    }
#endif
    return 0;
}
