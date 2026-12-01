// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: the jump target is never defined.
int main() {
#if defined(__8008__)
    asm {
        hlt
        jmp nowhere
        hlt
    }
#endif
    return 0;
}
