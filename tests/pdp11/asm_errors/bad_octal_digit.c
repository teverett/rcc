// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a valid octal number
// rcc rejects this asm block: A leading 0 means octal.
int main() {
#if defined(__PDP11__)
    asm {
        mov #08,r0
    }
#endif
    return 0;
}
