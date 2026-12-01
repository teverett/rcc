// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes 3 operands, not 2
// rcc rejects this asm block: ADDL3 has three operands.
int main() {
#if defined(__VAX__)
    asm {
        addl3 r1,r2
    }
#endif
    return 0;
}
