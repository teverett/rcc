// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: destination must be 'w' or 'f'
// EXPECT_ERROR_TEXT: in 'incf 0x20, ac'
// rcc rejects this asm block: the destination must name w or f, not a register.
int main() {
#if defined(__PIC16__)
    asm {
        incf 0x20, ac
        nop
    }
#endif
    return 0;
}
