// An instruction name as an equate.
// EXPECT_ERROR: 'sza' is an instruction name and can't be redefined
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        sza = 5
    }
#endif
    return 0;
}
