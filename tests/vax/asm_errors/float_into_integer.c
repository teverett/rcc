// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a floating constant needs a floating-point operand
// rcc rejects this asm block: MOVL's operand is an integer.
int main() {
#if defined(__VAX__)
    asm {
        movl #2.5,r0
    }
#endif
    return 0;
}
