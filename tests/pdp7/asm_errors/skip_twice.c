// The same operate member twice.
// EXPECT_ERROR: 'sza' appears twice
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        sza sza
    }
#endif
    return 0;
}
