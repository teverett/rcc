// 8 isn't an octal digit.
// EXPECT_ERROR: '0108' isn't a valid octal number
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac 0108
    }
#endif
    return 0;
}
