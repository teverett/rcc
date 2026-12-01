// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't be a modify or write operand
// rcc rejects this asm block: a literal can't be a write operand.
int main() {
#if defined(__VAX__)
    asm {
        movl r1,#5
    }
#endif
    return 0;
}
