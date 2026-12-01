// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lmm' isn't an 8008 instruction - 11 111 111 is HLT
// rcc rejects this asm block: LMM would be 0xff, which is HLT.
int main() {
#if defined(__8008__)
    asm {
        hlt
        lmm
        hlt
    }
#endif
    return 0;
}
