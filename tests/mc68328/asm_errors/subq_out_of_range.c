// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: quick value 9 out of range 1..8
// rcc rejects this asm block: SUBQ takes 1..8.
int main() {
#ifdef __MC68328__
    asm {
        subq.w #9,d1
    }
#endif
    return 0;
}
