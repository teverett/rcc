// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't be a modify or write operand
// rcc rejects this asm block: an immediate can't be a modify operand.
int main() {
#if defined(__VAX__)
    asm {
        incl #5
    }
#endif
    return 0;
}
