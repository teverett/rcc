// An operate mnemonic with an IOT.
// EXPECT_ERROR: 'ion' (in-out transfer) can't combine with 'cla'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        cla ion
    }
#endif
    return 0;
}
