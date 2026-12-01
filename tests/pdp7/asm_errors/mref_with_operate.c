// A memory reference with an operate mnemonic.
// EXPECT_ERROR: can't combine with 'lac'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac cla
    }
#endif
    return 0;
}
