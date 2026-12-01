// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: with post-increment/pre-decrement is undefined
// rcc rejects this asm block: the manual leaves ld r26, X+ undefined.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ld r26, ai (r26)
        nop
    }
#endif
    return 0;
}
