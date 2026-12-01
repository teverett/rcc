// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ba' target must be a label
// rcc rejects this asm block: a branch to a number instead of a label.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ba 8
        nop
    }
#endif
    return 0;
}
