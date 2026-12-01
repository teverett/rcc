// Alpha IEEE mult with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221443 0x58220443 0x58220C43 0x58221C43 0x58223443 0x58222443
// EXPECT_WORDS: 0x58222C43 0x58223C43 0x5822B443 0x5822A443 0x5822AC43 0x5822BC43
// EXPECT_WORDS: 0x5822F443 0x5822E443 0x5822EC43 0x5822FC43
int main() {
#if defined(__alpha__)
    asm {
        mult f1,f2,f3
        mult/c f1,f2,f3
        mult/m f1,f2,f3
        mult/d f1,f2,f3
        mult/u f1,f2,f3
        mult/uc f1,f2,f3
        mult/um f1,f2,f3
        mult/ud f1,f2,f3
        mult/su f1,f2,f3
        mult/suc f1,f2,f3
        mult/sum f1,f2,f3
        mult/sud f1,f2,f3
        mult/sui f1,f2,f3
        mult/suic f1,f2,f3
        mult/suim f1,f2,f3
        mult/suid f1,f2,f3
    }
#endif
    return 0;
}
