// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: bit number 8 is out of range 0-7
// EXPECT_ERROR_TEXT: in 'setb acc.8'
// rcc rejects this asm block: a byte has bits 0-7.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        setb acc.8
        nop
    }
#endif
    return 0;
}
