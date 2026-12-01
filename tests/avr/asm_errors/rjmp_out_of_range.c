// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rjmp': target out of range (-2048..2047 words)
// rcc rejects this asm block: rjmp reaches only 2048 words either way; 0x2000 is farther.
int main() {
#if defined(__AVR__)
    asm {
        rjmp_far = 0x2000
        rjmp rjmp_far
        nop
    }
#endif
    return 0;
}
