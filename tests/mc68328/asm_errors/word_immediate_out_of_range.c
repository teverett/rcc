// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: out of range
// rcc rejects this asm block: a word immediate must fit in 16 bits.
int main() {
#ifdef __MC68328__
    asm {
        move.w #70000,d2
    }
#endif
    return 0;
}
