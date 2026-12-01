// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bit number '#8' is out of range #0..#7
// rcc rejects this asm block: bits are numbered 0-7.
int main() {
#if defined(__STM8__)
    asm {
        nop
        bres $1234,#8
        nop
    }
#endif
    return 0;
}
