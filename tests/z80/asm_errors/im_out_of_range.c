// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'im': mode 3 doesn't exist (0, 1 or 2)
// rcc rejects this asm block: an interrupt mode that doesn't exist.
int main() {
#if defined(__Z80__)
    asm {
        nop
        im 3
        nop
    }
#endif
    return 0;
}
