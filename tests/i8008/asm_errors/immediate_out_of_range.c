// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mvi': immediate 4660 doesn't fit in a byte (-128..255)
// rcc rejects this asm block: the immediate doesn't fit in a byte.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mvi b, 0x1234
        hlt
    }
#endif
    return 0;
}
