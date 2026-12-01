// opr's raw field stops below bit 4 (law).
// EXPECT_ERROR: 'opr' field 020000 is out of range
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        opr 020000
    }
#endif
    return 0;
}
