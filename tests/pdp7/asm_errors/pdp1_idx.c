// PDP-1 idx: the PDP-7 increments with isz.
// EXPECT_ERROR: unknown instruction 'idx'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        idx 0100
    }
#endif
    return 0;
}
