// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a scaled index
// rcc rejects this asm block: scale factors are a 68020 addressing mode.
int main() {
#ifdef __MC68328__
    asm {
        lea 2(a0,d1.w*4),a1
    }
#endif
    return 0;
}
