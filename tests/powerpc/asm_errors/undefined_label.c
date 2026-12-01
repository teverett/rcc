// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to an undefined label.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        bne nowhere
        nop
    Pdone:
    }
#endif
    return 0;
}
