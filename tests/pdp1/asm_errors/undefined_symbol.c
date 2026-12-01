// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: nowhere isn't defined.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac nowhere
        hlt
    }
#endif
    return 0;
}
