// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: number '99999999999999999999999' is too large
// rcc rejects this asm block: the number doesn't fit in 32 bits.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mvi a, 99999999999999999999999
        hlt
    }
#endif
    return 0;
}
