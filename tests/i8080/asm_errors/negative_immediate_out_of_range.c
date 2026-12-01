// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'cpi': immediate -129 doesn't fit in a byte (-128..255)
// rcc rejects this asm block: -129 doesn't fit in 8 bits.
int main() {
#if defined(__8080__)
    asm {
        nop
        cpi -129
        nop
    }
#endif
    return 0;
}
