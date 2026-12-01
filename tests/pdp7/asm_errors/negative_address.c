// A negative memory reference address.
// EXPECT_ERROR: is outside the 13-bit address field
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        dac -1
    }
#endif
    return 0;
}
