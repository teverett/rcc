// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't jump to a register
// rcc rejects this asm block: JSR's register mode is an illegal instruction.
int main() {
#if defined(__PDP11__)
    asm {
        jsr pc,r2
    }
#endif
    return 0;
}
