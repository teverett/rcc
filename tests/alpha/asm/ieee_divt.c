// Alpha IEEE divt with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221463 0x58220463 0x58220C63 0x58221C63 0x58223463 0x58222463
// EXPECT_WORDS: 0x58222C63 0x58223C63 0x5822B463 0x5822A463 0x5822AC63 0x5822BC63
// EXPECT_WORDS: 0x5822F463 0x5822E463 0x5822EC63 0x5822FC63
int main() {
#if defined(__alpha__)
    asm {
        divt f1,f2,f3
        divt/c f1,f2,f3
        divt/m f1,f2,f3
        divt/d f1,f2,f3
        divt/u f1,f2,f3
        divt/uc f1,f2,f3
        divt/um f1,f2,f3
        divt/ud f1,f2,f3
        divt/su f1,f2,f3
        divt/suc f1,f2,f3
        divt/sum f1,f2,f3
        divt/sud f1,f2,f3
        divt/sui f1,f2,f3
        divt/suic f1,f2,f3
        divt/suim f1,f2,f3
        divt/suid f1,f2,f3
    }
#endif
    return 0;
}
