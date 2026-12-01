// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: '%o1' is a register name and can't be a label
// rcc rejects this asm block: a register name used as a label.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        %o1: nop
    }
#endif
    return 0;
}
