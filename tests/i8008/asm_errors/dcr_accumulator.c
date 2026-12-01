// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'dcr' can't target 'a' - the 8008 can only increment/decrement b/c/d/e/h/l
// rcc rejects this asm block: the 8008 can't decrement A (00 000 001 is HLT).
int main() {
#if defined(__8008__)
    asm {
        hlt
        dcr a
        hlt
    }
#endif
    return 0;
}
