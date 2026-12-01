// Bracketed addressing.
// EXPECT_ERROR: '[...]' addressing
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac [0100]
    }
#endif
    return 0;
}
