// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inr' can't target 'm' - the 8008 can only increment/decrement b/c/d/e/h/l
// rcc rejects this asm block: the 8008 can't increment memory (00 111 000 is undefined).
int main() {
#if defined(__8008__)
    asm {
        hlt
        inr m
        hlt
    }
#endif
    return 0;
}
