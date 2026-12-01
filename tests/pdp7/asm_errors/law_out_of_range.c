// law N past 017777.
// EXPECT_ERROR: use 'lam -N'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        law 020000
    }
#endif
    return 0;
}
