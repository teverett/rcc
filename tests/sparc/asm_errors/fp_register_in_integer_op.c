// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand must be a register or a constant
// rcc rejects this asm block: a floating-point register in an integer op.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%f2,%o3
    }
#endif
    return 0;
}
