// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: must be 0..63 words back
// rcc rejects this asm block: SOB only branches backward.
int main() {
#if defined(__PDP11__)
    asm {
        sob r1,sob_after
        nop
sob_after:
        nop
    }
#endif
    return 0;
}
