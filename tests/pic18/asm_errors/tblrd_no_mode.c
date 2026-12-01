// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs its table-pointer mode written onto the mnemonic
// EXPECT_ERROR_TEXT: in 'tblrd'
// rcc rejects this asm block: TBLRD needs *, *+, *- or +*.
int main() {
#if defined(__PIC18__)
    asm {
        tblrd
        nop
    }
#endif
    return 0;
}
