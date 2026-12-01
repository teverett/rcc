// Two indirect bits.
// EXPECT_ERROR: 'i' appears twice
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac i i 0100
    }
#endif
    return 0;
}
