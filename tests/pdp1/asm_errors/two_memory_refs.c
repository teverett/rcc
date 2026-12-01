// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'dac' can't combine with 'lac'
// rcc rejects this asm block: memory-reference instructions don't combine.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac dac
        hlt
    }
#endif
    return 0;
}
