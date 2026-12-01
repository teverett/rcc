// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown size suffix '.x'
// rcc rejects this asm block: only .b/.w/.l/.s are sizes.
int main() {
#ifdef __MC68328__
    asm {
        move.x d0,d1
    }
#endif
    return 0;
}
