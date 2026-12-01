// A memory reference address past the 13-bit field.
// EXPECT_ERROR: address 020000 is outside the 13-bit address field
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac 020000
    }
#endif
    return 0;
}
