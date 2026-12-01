// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: accumulator 16 out of range (0-15)
// rcc rejects this asm block: There are sixteen accumulators, 0-15 (0-017).
int main() {
#if defined(__PDP10__)
    asm {
        move 16,0100
    }
#endif
    return 0;
}
