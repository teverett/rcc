// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ctz': target 0xffff is outside the 8008's 14-bit address space (0x0000-0x3fff)
// rcc rejects this asm block: the 8008 only has a 14-bit address space.
int main() {
#if defined(__8008__)
    asm {
        hlt
        ctz 0xffff
        hlt
    }
#endif
    return 0;
}
