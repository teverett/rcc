// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: bit address 256 is out of range 0-255
// EXPECT_ERROR_TEXT: in 'setb 256'
// rcc rejects this asm block: bit addresses are 8 bits.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        setb 256
        nop
    }
#endif
    return 0;
}
