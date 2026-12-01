// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: with post-increment/pre-decrement is undefined
// rcc rejects this asm block: the manual leaves lpm r31, Z+ undefined.
int main() {
#if defined(__AVR__)
    asm {
        nop
        lpm r31, ai (r30)
        nop
    }
#endif
    return 0;
}
