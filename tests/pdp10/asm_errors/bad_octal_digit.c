// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a valid octal number
// rcc rejects this asm block: 8 isn't an octal digit.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,0128
    }
#endif
    return 0;
}
