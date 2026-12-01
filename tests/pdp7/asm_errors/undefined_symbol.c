// An undefined symbol.
// EXPECT_ERROR: undefined symbol 'nowhere'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac nowhere
    }
#endif
    return 0;
}
