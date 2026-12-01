// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: is outside 0..7
// rcc rejects this asm block: SPL's priority is 3 bits.
int main() {
#if defined(__PDP11__)
    asm {
        spl 8
    }
#endif
    return 0;
}
