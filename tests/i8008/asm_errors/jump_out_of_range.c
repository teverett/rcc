// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp': target 0x4000 is outside the 8008's 14-bit address space (0x0000-0x3fff)
// rcc rejects this asm block: the 8008 only has a 14-bit address space.
int main() {
#if defined(__8008__)
    asm {
        hlt
        jmp 0x4000
        hlt
    }
#endif
    return 0;
}
