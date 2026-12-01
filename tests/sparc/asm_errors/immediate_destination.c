// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand must be an integer register
// rcc rejects this asm block: an immediate destination.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%o2,5
    }
#endif
    return 0;
}
