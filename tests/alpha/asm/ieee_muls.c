// Alpha IEEE muls with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221043 0x58220043 0x58220843 0x58221843 0x58223043 0x58222043
// EXPECT_WORDS: 0x58222843 0x58223843 0x5822B043 0x5822A043 0x5822A843 0x5822B843
// EXPECT_WORDS: 0x5822F043 0x5822E043 0x5822E843 0x5822F843
int main() {
#if defined(__alpha__)
    asm {
        muls f1,f2,f3
        muls/c f1,f2,f3
        muls/m f1,f2,f3
        muls/d f1,f2,f3
        muls/u f1,f2,f3
        muls/uc f1,f2,f3
        muls/um f1,f2,f3
        muls/ud f1,f2,f3
        muls/su f1,f2,f3
        muls/suc f1,f2,f3
        muls/sum f1,f2,f3
        muls/sud f1,f2,f3
        muls/sui f1,f2,f3
        muls/suic f1,f2,f3
        muls/suim f1,f2,f3
        muls/suid f1,f2,f3
    }
#endif
    return 0;
}
