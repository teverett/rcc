// PDP-11 mov.
// EXPECT_ERROR: comma-separated
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        mov 1, 2
    }
#endif
    return 0;
}
