// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'movc' only reads 'a,@a+dptr' or 'a,@a+pc'
// EXPECT_ERROR_TEXT: in 'movc a, @dptr'
// rcc rejects this asm block: MOVC always indexes code memory by A.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        movc a, @dptr
        nop
    }
#endif
    return 0;
}
