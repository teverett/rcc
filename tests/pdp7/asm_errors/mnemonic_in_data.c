// A mnemonic inside a data word.
// EXPECT_ERROR: can't appear inside a data word
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        5 sza
    }
#endif
    return 0;
}
