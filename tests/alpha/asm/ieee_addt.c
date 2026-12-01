// Alpha IEEE addt with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221403 0x58220403 0x58220C03 0x58221C03 0x58223403 0x58222403
// EXPECT_WORDS: 0x58222C03 0x58223C03 0x5822B403 0x5822A403 0x5822AC03 0x5822BC03
// EXPECT_WORDS: 0x5822F403 0x5822E403 0x5822EC03 0x5822FC03
int main() {
#if defined(__alpha__)
    asm {
        addt f1,f2,f3
        addt/c f1,f2,f3
        addt/m f1,f2,f3
        addt/d f1,f2,f3
        addt/u f1,f2,f3
        addt/uc f1,f2,f3
        addt/um f1,f2,f3
        addt/ud f1,f2,f3
        addt/su f1,f2,f3
        addt/suc f1,f2,f3
        addt/sum f1,f2,f3
        addt/sud f1,f2,f3
        addt/sui f1,f2,f3
        addt/suic f1,f2,f3
        addt/suim f1,f2,f3
        addt/suid f1,f2,f3
    }
#endif
    return 0;
}
