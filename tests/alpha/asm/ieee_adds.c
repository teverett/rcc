// Alpha IEEE adds with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221003 0x58220003 0x58220803 0x58221803 0x58223003 0x58222003
// EXPECT_WORDS: 0x58222803 0x58223803 0x5822B003 0x5822A003 0x5822A803 0x5822B803
// EXPECT_WORDS: 0x5822F003 0x5822E003 0x5822E803 0x5822F803
int main() {
#if defined(__alpha__)
    asm {
        adds f1,f2,f3
        adds/c f1,f2,f3
        adds/m f1,f2,f3
        adds/d f1,f2,f3
        adds/u f1,f2,f3
        adds/uc f1,f2,f3
        adds/um f1,f2,f3
        adds/ud f1,f2,f3
        adds/su f1,f2,f3
        adds/suc f1,f2,f3
        adds/sum f1,f2,f3
        adds/sud f1,f2,f3
        adds/sui f1,f2,f3
        adds/suic f1,f2,f3
        adds/suim f1,f2,f3
        adds/suid f1,f2,f3
    }
#endif
    return 0;
}
