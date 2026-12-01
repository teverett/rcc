// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'int' vector must be a number
// rcc rejects this asm block: INT's operand is an immediate.
int main() {
#if defined(__M16C__)
    asm {
        nop
        int r0
        nop
    }
#endif
    return 0;
}
