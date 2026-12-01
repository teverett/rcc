// Alpha IEEE subs with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221023 0x58220023 0x58220823 0x58221823 0x58223023 0x58222023
// EXPECT_WORDS: 0x58222823 0x58223823 0x5822B023 0x5822A023 0x5822A823 0x5822B823
// EXPECT_WORDS: 0x5822F023 0x5822E023 0x5822E823 0x5822F823
int main() {
#if defined(__alpha__)
    asm {
        subs f1,f2,f3
        subs/c f1,f2,f3
        subs/m f1,f2,f3
        subs/d f1,f2,f3
        subs/u f1,f2,f3
        subs/uc f1,f2,f3
        subs/um f1,f2,f3
        subs/ud f1,f2,f3
        subs/su f1,f2,f3
        subs/suc f1,f2,f3
        subs/sum f1,f2,f3
        subs/sud f1,f2,f3
        subs/sui f1,f2,f3
        subs/suic f1,f2,f3
        subs/suim f1,f2,f3
        subs/suid f1,f2,f3
    }
#endif
    return 0;
}
