// The same label twice.
// EXPECT_ERROR: label 'x7' is defined twice
// EXPECT_ERROR_LINE: 8
int main() {
#if defined(__PDP7__)
    asm {
        x7: 1
        x7: 2
    }
#endif
    return 0;
}
