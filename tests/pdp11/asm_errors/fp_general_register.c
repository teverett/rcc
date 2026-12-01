// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs an FP accumulator
// rcc rejects this asm block: FSRC mode 0 is an FP accumulator, not R1.
int main() {
#if defined(__PDP11__)
    asm {
        ldf r1,ac0
    }
#endif
    return 0;
}
