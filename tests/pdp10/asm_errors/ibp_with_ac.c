// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a nonzero AC is 'adjbp'
// rcc rejects this asm block: IBP with a nonzero AC is ADJBP.
int main() {
#if defined(__PDP10__)
    asm {
        ibp 2,0100
    }
#endif
    return 0;
}
