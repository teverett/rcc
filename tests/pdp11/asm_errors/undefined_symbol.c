// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: NOWHERE is never defined.
int main() {
#if defined(__PDP11__)
    asm {
        mov nowhere,r0
    }
#endif
    return 0;
}
