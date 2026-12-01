// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movff': 0xFFF (PCL/TOSU/TOSH/TOSL) can't be MOVFF's destination
// EXPECT_ERROR_TEXT: in 'movff 0x20, 0xfff'
// rcc rejects this asm block: MOVFF can't write TOSU (DS39500A, MOVFF).
int main() {
#if defined(__PIC18__)
    asm {
        movff 0x20, 0xfff
        nop
    }
#endif
    return 0;
}
