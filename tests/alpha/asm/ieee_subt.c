// Alpha IEEE subt with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x58221423 0x58220423 0x58220C23 0x58221C23 0x58223423 0x58222423
// EXPECT_WORDS: 0x58222C23 0x58223C23 0x5822B423 0x5822A423 0x5822AC23 0x5822BC23
// EXPECT_WORDS: 0x5822F423 0x5822E423 0x5822EC23 0x5822FC23
int main() {
#if defined(__alpha__)
    asm {
        subt f1,f2,f3
        subt/c f1,f2,f3
        subt/m f1,f2,f3
        subt/d f1,f2,f3
        subt/u f1,f2,f3
        subt/uc f1,f2,f3
        subt/um f1,f2,f3
        subt/ud f1,f2,f3
        subt/su f1,f2,f3
        subt/suc f1,f2,f3
        subt/sum f1,f2,f3
        subt/sud f1,f2,f3
        subt/sui f1,f2,f3
        subt/suic f1,f2,f3
        subt/suim f1,f2,f3
        subt/suid f1,f2,f3
    }
#endif
    return 0;
}
