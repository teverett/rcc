// Two memory reference mnemonics.
// EXPECT_ERROR: 'dac' can't combine with 'lac'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac dac 0100
    }
#endif
    return 0;
}
