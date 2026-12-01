// An operate mnemonic with an EAE one.
// EXPECT_ERROR: 'lmq' (EAE) can't combine with 'cla'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        cla lmq
    }
#endif
    return 0;
}
