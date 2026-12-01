// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: outside the -128..127 range of a relative branch
// rcc rejects this asm block: JRA reaches -128..127 bytes.
int main() {
#if defined(__STM8__)
    asm {
        nop
        jra $9000
        nop
    }
#endif
    return 0;
}
