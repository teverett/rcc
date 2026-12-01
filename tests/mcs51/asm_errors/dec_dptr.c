// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'dec dptr' doesn't exist
// EXPECT_ERROR_TEXT: in 'dec dptr'
// rcc rejects this asm block: the 8051 can only increment DPTR.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        dec dptr
        nop
    }
#endif
    return 0;
}
