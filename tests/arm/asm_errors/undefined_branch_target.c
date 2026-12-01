// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to a label that is never defined.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        b nowhere
        nop
    }
#endif
    return 0;
}
