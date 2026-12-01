// EXPECT_ERROR: unterminated string constant
// EXPECT_ERROR_LINE: 5
// A string constant needs its closing quote.
int main() {
    asm { say 'oops }
    return 0;
}
