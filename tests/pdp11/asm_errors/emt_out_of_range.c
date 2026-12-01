// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: is outside 0..255
// rcc rejects this asm block: EMT's code is one byte.
int main() {
#if defined(__PDP11__)
    asm {
        emt 256
    }
#endif
    return 0;
}
