// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes no operand
// rcc rejects this asm block: HALT has no operand.
int main() {
#if defined(__PDP11__)
    asm {
        halt r0
    }
#endif
    return 0;
}
