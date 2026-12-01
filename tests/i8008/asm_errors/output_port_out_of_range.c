// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'out': port 7 is out of range (8-31)
// rcc rejects this asm block: OUT only reaches ports 8-31.
int main() {
#if defined(__8008__)
    asm {
        hlt
        out 7
        hlt
    }
#endif
    return 0;
}
