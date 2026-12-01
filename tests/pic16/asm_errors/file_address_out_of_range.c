// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: file address 133 doesn't fit
// EXPECT_ERROR_TEXT: in 'movf 0x85, w'
// rcc rejects this asm block: a file address is a 7-bit field (0-0x7F); banks come from STATUS<RP1:RP0>.
int main() {
#if defined(__PIC16__)
    asm {
        movf 0x85, w
        nop
    }
#endif
    return 0;
}
