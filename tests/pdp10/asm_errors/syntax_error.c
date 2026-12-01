// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error
// rcc rejects this asm block: An unterminated bracket is a syntax error.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,1
        move 1,[3+4
    }
#endif
    return 0;
}
