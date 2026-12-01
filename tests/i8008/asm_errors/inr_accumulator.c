// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inr' can't target 'a' - the 8008 can only increment/decrement b/c/d/e/h/l
// rcc rejects this asm block: the 8008 can't increment A (00 000 000 is HLT).
int main() {
#if defined(__8008__)
    asm {
        hlt
        inr a
        hlt
    }
#endif
    return 0;
}
