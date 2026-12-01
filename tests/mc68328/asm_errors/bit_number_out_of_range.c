// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: bit number 9 out of range 0..7
// rcc rejects this asm block: a memory bit operation addresses one byte.
int main() {
#ifdef __MC68328__
    asm {
        bset #9,(a0)
    }
#endif
    return 0;
}
