// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inp': port 8 is out of range (0-7)
// rcc rejects this asm block: INP only reaches ports 0-7.
int main() {
#if defined(__8008__)
    asm {
        hlt
        inp 8
        hlt
    }
#endif
    return 0;
}
