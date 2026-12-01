// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fadds' operand must be a floating-point register
// rcc rejects this asm block: an integer register in a floating-point op.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        fadds %o1,%f2,%f3
    }
#endif
    return 0;
}
