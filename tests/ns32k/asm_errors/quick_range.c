// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: quick value 8 is outside -8..7
// rcc rejects this asm block: a quick operand is four signed bits.
int main() {
#if defined(__NS32K__)
    asm {
        addqd 8, r0
    }
#endif
    return 0;
}
