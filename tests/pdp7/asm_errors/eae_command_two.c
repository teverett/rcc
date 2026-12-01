// EAE command 2 is unused.
// EXPECT_ERROR: EAE command 2
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        eae 0200
    }
#endif
    return 0;
}
