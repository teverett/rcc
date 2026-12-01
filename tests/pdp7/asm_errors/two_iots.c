// Two IOTs in one word.
// EXPECT_ERROR: 'clon' can't combine with 'ion'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        ion clon
    }
#endif
    return 0;
}
