// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'enter' frame size 300 is out of range (0..255)
// rcc rejects this asm block: ENTER #IMM8.
int main() {
#if defined(__M16C__)
    asm {
        nop
        enter 300
        nop
    }
#endif
    return 0;
}
