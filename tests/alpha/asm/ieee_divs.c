// Alpha IEEE divs with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221063 0x58220063 0x58220863 0x58221863 0x58223063 0x58222063
// EXPECT_WORDS: 0x58222863 0x58223863 0x5822B063 0x5822A063 0x5822A863 0x5822B863
// EXPECT_WORDS: 0x5822F063 0x5822E063 0x5822E863 0x5822F863
int main() {
#if defined(__alpha__)
    asm {
        divs f1,f2,f3
        divs/c f1,f2,f3
        divs/m f1,f2,f3
        divs/d f1,f2,f3
        divs/u f1,f2,f3
        divs/uc f1,f2,f3
        divs/um f1,f2,f3
        divs/ud f1,f2,f3
        divs/su f1,f2,f3
        divs/suc f1,f2,f3
        divs/sum f1,f2,f3
        divs/sud f1,f2,f3
        divs/sui f1,f2,f3
        divs/suic f1,f2,f3
        divs/suim f1,f2,f3
        divs/suid f1,f2,f3
    }
#endif
    return 0;
}
