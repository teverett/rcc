// lam takes only a negative number.
// EXPECT_ERROR: 'lam' loads a negative number
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lam 5
    }
#endif
    return 0;
}
