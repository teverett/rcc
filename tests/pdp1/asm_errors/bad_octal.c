// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: '0108' isn't a valid octal number
// rcc rejects this asm block: 8 isn't an octal digit.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac 0108
        hlt
    }
#endif
    return 0;
}
