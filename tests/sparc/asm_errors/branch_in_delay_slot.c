// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'ba' in the delay slot of 'ba' (a DCTI couple) isn't supported
// rcc rejects this asm block: a branch in a branch's delay slot (DCTI couple).
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ba sk_1
        ba sk_1
    sk_1:
    }
#endif
    return 0;
}
