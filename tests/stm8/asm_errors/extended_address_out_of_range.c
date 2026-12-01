// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is out of range 0-0xFFFFFF
// rcc rejects this asm block: an extended address is 24-bit.
int main() {
#if defined(__STM8__)
    asm {
        nop
        callf $1000000
        nop
    }
#endif
    return 0;
}
