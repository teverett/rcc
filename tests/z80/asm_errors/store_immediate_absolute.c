// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' can't store a value straight to [nn]
// rcc rejects this asm block: LD (nn),n, which doesn't exist.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld [0x4000], 5
        nop
    }
#endif
    return 0;
}
