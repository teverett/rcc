// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: doesn't fit in a byte
// rcc rejects this asm block: a byte immediate holds -128..255.
int main() {
#if defined(__NS32K__)
    asm {
        movb $256, r0
    }
#endif
    return 0;
}
