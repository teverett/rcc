// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: direct address 256 is out of range 0-255
// EXPECT_ERROR_TEXT: in 'mov 256, a'
// rcc rejects this asm block: direct addresses are 8 bits.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov 256, a
        nop
    }
#endif
    return 0;
}
