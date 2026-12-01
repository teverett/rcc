// A number past 18 bits.
// EXPECT_ERROR: doesn't fit an 18-bit word
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        01000000
    }
#endif
    return 0;
}
