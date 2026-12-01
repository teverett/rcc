// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: doesn't fit in 16 bits
// rcc rejects this asm block: -32769 doesn't fit in a 16-bit index word.
int main() {
#if defined(__PDP11__)
    asm {
        mov -32769(r1),r0
    }
#endif
    return 0;
}
