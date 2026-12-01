// Alpha FIX square root (VAX and IEEE) with every qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x53E21143 0x53E20143 0x53E23143 0x53E22143 0x53E29143 0x53E28143
// EXPECT_WORDS: 0x53E2B143 0x53E2A143 0x53E21543 0x53E20543 0x53E23543 0x53E22543
// EXPECT_WORDS: 0x53E29543 0x53E28543 0x53E2B543 0x53E2A543 0x53E21163 0x53E20163
// EXPECT_WORDS: 0x53E20963 0x53E21963 0x53E23163 0x53E22163 0x53E22963 0x53E23963
// EXPECT_WORDS: 0x53E2B163 0x53E2A163 0x53E2A963 0x53E2B963 0x53E2F163 0x53E2E163
// EXPECT_WORDS: 0x53E2E963 0x53E2F963 0x53E21563 0x53E20563 0x53E20D63 0x53E21D63
// EXPECT_WORDS: 0x53E23563 0x53E22563 0x53E22D63 0x53E23D63 0x53E2B563 0x53E2A563
// EXPECT_WORDS: 0x53E2AD63 0x53E2BD63 0x53E2F563 0x53E2E563 0x53E2ED63 0x53E2FD63
int main() {
#if defined(__alpha__)
    asm {
        sqrtf f2,f3
        sqrtf/c f2,f3
        sqrtf/u f2,f3
        sqrtf/uc f2,f3
        sqrtf/s f2,f3
        sqrtf/sc f2,f3
        sqrtf/su f2,f3
        sqrtf/suc f2,f3
        sqrtg f2,f3
        sqrtg/c f2,f3
        sqrtg/u f2,f3
        sqrtg/uc f2,f3
        sqrtg/s f2,f3
        sqrtg/sc f2,f3
        sqrtg/su f2,f3
        sqrtg/suc f2,f3
        sqrts f2,f3
        sqrts/c f2,f3
        sqrts/m f2,f3
        sqrts/d f2,f3
        sqrts/u f2,f3
        sqrts/uc f2,f3
        sqrts/um f2,f3
        sqrts/ud f2,f3
        sqrts/su f2,f3
        sqrts/suc f2,f3
        sqrts/sum f2,f3
        sqrts/sud f2,f3
        sqrts/sui f2,f3
        sqrts/suic f2,f3
        sqrts/suim f2,f3
        sqrts/suid f2,f3
        sqrtt f2,f3
        sqrtt/c f2,f3
        sqrtt/m f2,f3
        sqrtt/d f2,f3
        sqrtt/u f2,f3
        sqrtt/uc f2,f3
        sqrtt/um f2,f3
        sqrtt/ud f2,f3
        sqrtt/su f2,f3
        sqrtt/suc f2,f3
        sqrtt/sum f2,f3
        sqrtt/sud f2,f3
        sqrtt/sui f2,f3
        sqrtt/suic f2,f3
        sqrtt/suim f2,f3
        sqrtt/suid f2,f3
    }
#endif
    return 0;
}
