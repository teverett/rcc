// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adi': immediate -129 doesn't fit in a byte (-128..255)
// rcc rejects this asm block: the immediate doesn't fit in a byte.
int main() {
#if defined(__8008__)
    asm {
        hlt
        adi -129
        hlt
    }
#endif
    return 0;
}
