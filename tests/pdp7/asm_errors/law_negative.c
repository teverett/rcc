// law with a negative number.
// EXPECT_ERROR: use 'lam -N'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        law -5
    }
#endif
    return 0;
}
