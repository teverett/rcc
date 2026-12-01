// PDP-11 clr.
// EXPECT_ERROR: unknown instruction 'clr'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        clr 0100
    }
#endif
    return 0;
}
