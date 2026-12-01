// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs a nonzero accumulator
// rcc rejects this asm block: ADJBP with AC 0 is IBP.
int main() {
#if defined(__PDP10__)
    asm {
        adjbp 0,0100
    }
#endif
    return 0;
}
