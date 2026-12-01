// Alpha IEEE conversions with every qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x5BE21583 0x5BE20583 0x5BE20D83 0x5BE21D83 0x5BE23583 0x5BE22583
// EXPECT_WORDS: 0x5BE22D83 0x5BE23D83 0x5BE2B583 0x5BE2A583 0x5BE2AD83 0x5BE2BD83
// EXPECT_WORDS: 0x5BE2F583 0x5BE2E583 0x5BE2ED83 0x5BE2FD83 0x5BE215E3 0x5BE205E3
// EXPECT_WORDS: 0x5BE20DE3 0x5BE21DE3 0x5BE235E3 0x5BE225E3 0x5BE22DE3 0x5BE23DE3
// EXPECT_WORDS: 0x5BE2B5E3 0x5BE2A5E3 0x5BE2ADE3 0x5BE2BDE3 0x5BE2F5E3 0x5BE2E5E3
// EXPECT_WORDS: 0x5BE2EDE3 0x5BE2FDE3 0x5BE21783 0x5BE20783 0x5BE20F83 0x5BE21F83
// EXPECT_WORDS: 0x5BE2F783 0x5BE2E783 0x5BE2EF83 0x5BE2FF83 0x5BE217C3 0x5BE207C3
// EXPECT_WORDS: 0x5BE20FC3 0x5BE21FC3 0x5BE2F7C3 0x5BE2E7C3 0x5BE2EFC3 0x5BE2FFC3
// EXPECT_WORDS: 0x5BE25583 0x5BE2D583
int main() {
#if defined(__alpha__)
    asm {
        cvtts f2,f3
        cvtts/c f2,f3
        cvtts/m f2,f3
        cvtts/d f2,f3
        cvtts/u f2,f3
        cvtts/uc f2,f3
        cvtts/um f2,f3
        cvtts/ud f2,f3
        cvtts/su f2,f3
        cvtts/suc f2,f3
        cvtts/sum f2,f3
        cvtts/sud f2,f3
        cvtts/sui f2,f3
        cvtts/suic f2,f3
        cvtts/suim f2,f3
        cvtts/suid f2,f3
        cvttq f2,f3
        cvttq/c f2,f3
        cvttq/m f2,f3
        cvttq/d f2,f3
        cvttq/v f2,f3
        cvttq/vc f2,f3
        cvttq/vm f2,f3
        cvttq/vd f2,f3
        cvttq/sv f2,f3
        cvttq/svc f2,f3
        cvttq/svm f2,f3
        cvttq/svd f2,f3
        cvttq/svi f2,f3
        cvttq/svic f2,f3
        cvttq/svim f2,f3
        cvttq/svid f2,f3
        cvtqs f2,f3
        cvtqs/c f2,f3
        cvtqs/m f2,f3
        cvtqs/d f2,f3
        cvtqs/sui f2,f3
        cvtqs/suic f2,f3
        cvtqs/suim f2,f3
        cvtqs/suid f2,f3
        cvtqt f2,f3
        cvtqt/c f2,f3
        cvtqt/m f2,f3
        cvtqt/d f2,f3
        cvtqt/sui f2,f3
        cvtqt/suic f2,f3
        cvtqt/suim f2,f3
        cvtqt/suid f2,f3
        cvtst f2,f3
        cvtst/s f2,f3
    }
#endif
    return 0;
}
