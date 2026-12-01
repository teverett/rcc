// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: index register 16 out of range
// rcc rejects this asm block: Index registers are accumulators 1-15 (0 means none).
int main() {
#if defined(__PDP10__)
    asm {
        move 1,0100(020)
    }
#endif
    return 0;
}
