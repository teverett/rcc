// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: at most two operands
// rcc rejects this asm block: An instruction has at most an AC and E.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,2,3
    }
#endif
    return 0;
}
