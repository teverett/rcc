// Alpha IEEE compares.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221483 0x5822B483 0x582214A3 0x5822B4A3 0x582214C3 0x5822B4C3
// EXPECT_WORDS: 0x582214E3 0x5822B4E3
int main() {
#if defined(__alpha__)
    asm {
        cmptun f1,f2,f3
        cmptun/su f1,f2,f3
        cmpteq f1,f2,f3
        cmpteq/su f1,f2,f3
        cmptlt f1,f2,f3
        cmptlt/su f1,f2,f3
        cmptle f1,f2,f3
        cmptle/su f1,f2,f3
    }
#endif
    return 0;
}
