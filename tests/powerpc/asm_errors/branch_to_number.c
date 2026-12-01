// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: target must be a label, not a number
// rcc rejects this asm block: a relative branch to a bare number.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        beq 8
        nop
    Pdone:
    }
#endif
    return 0;
}
