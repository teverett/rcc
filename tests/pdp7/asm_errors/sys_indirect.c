// sys already includes the indirect bit.
// EXPECT_ERROR: 'sys' already has the indirect bit set
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        sys i 5
    }
#endif
    return 0;
}
