// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: doesn't fit an 18-bit word
// rcc rejects this asm block: the number doesn't fit a PDP-1 word.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        law 01000000
        hlt
    }
#endif
    return 0;
}
