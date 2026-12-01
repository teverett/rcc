// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: doesn't fit in a word
// rcc rejects this asm block: -32769 doesn't fit a word immediate.
int main() {
#if defined(__VAX__)
    asm {
        movw #-32769,r0
    }
#endif
    return 0;
}
