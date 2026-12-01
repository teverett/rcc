// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: the target label doesn't exist.
int main() {
#if defined(__M16C__)
    asm {
        nop
        jmp nowhere
        nop
    }
#endif
    return 0;
}
