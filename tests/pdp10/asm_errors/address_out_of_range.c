// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: address 01000000 out of range
// rcc rejects this asm block: Y is an 18-bit field.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,01000000
    }
#endif
    return 0;
}
