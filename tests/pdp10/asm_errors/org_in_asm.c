// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'org' must come before the first word
// rcc rejects this asm block: org can't move the location counter after code.
int main() {
#if defined(__PDP10__)
    asm {
        org 020000
    }
#endif
    return 0;
}
