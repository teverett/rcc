// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't use FP accumulator
// rcc rejects this asm block: LDCIF's source is an integer, not an accumulator.
int main() {
#if defined(__PDP11__)
    asm {
        ldcif ac1,ac0
    }
#endif
    return 0;
}
