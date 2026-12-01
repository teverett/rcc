// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: nowhere is never defined.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,nowhere
    }
#endif
    return 0;
}
