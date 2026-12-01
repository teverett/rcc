// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mvi': immediate 256 doesn't fit in a byte (-128..255)
// rcc rejects this asm block: 256 doesn't fit in 8 bits.
int main() {
#if defined(__8080__)
    asm {
        nop
        mvi a, 256
        nop
    }
#endif
    return 0;
}
