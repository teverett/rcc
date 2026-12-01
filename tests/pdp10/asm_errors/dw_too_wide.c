// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: doesn't fit in 36 bits
// rcc rejects this asm block: A data word holds 36 bits.
int main() {
#if defined(__PDP10__)
    asm {
        jrst over
        dw 01000000000000
        over:
    }
#endif
    return 0;
}
