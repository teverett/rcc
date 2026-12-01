// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to a label that does not exist.
int main() {
#if defined(__alpha__)
    asm {
        nop
        bne t0,nowhere
        nop
    }
#endif
    return 0;
}
