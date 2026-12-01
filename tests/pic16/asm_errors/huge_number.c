// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: number '99999999999' is too large
// EXPECT_ERROR_TEXT: in 'incf 99999999999, f'
// rcc rejects this asm block: the constant doesn't fit in 32 bits, let alone a file address.
int main() {
#if defined(__PIC16__)
    asm {
        incf 99999999999, f
        nop
    }
#endif
    return 0;
}
