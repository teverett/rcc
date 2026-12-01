// Alpha VAX compares.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x542214A3 0x542294A3 0x542214C3 0x542294C3 0x542214E3 0x542294E3
int main() {
#if defined(__alpha__)
    asm {
        cmpgeq f1,f2,f3
        cmpgeq/s f1,f2,f3
        cmpglt f1,f2,f3
        cmpglt/s f1,f2,f3
        cmpgle f1,f2,f3
        cmpgle/s f1,f2,f3
    }
#endif
    return 0;
}
