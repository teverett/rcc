// Alpha VAX conversions with every qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x57E213C3 0x57E203C3 0x57E233C3 0x57E223C3 0x57E293C3 0x57E283C3
// EXPECT_WORDS: 0x57E2B3C3 0x57E2A3C3 0x57E21583 0x57E20583 0x57E23583 0x57E22583
// EXPECT_WORDS: 0x57E29583 0x57E28583 0x57E2B583 0x57E2A583 0x57E215A3 0x57E205A3
// EXPECT_WORDS: 0x57E235A3 0x57E225A3 0x57E295A3 0x57E285A3 0x57E2B5A3 0x57E2A5A3
// EXPECT_WORDS: 0x57E215E3 0x57E205E3 0x57E235E3 0x57E225E3 0x57E295E3 0x57E285E3
// EXPECT_WORDS: 0x57E2B5E3 0x57E2A5E3 0x57E21783 0x57E20783 0x57E217C3 0x57E207C3
int main() {
#if defined(__alpha__)
    asm {
        cvtdg f2,f3
        cvtdg/c f2,f3
        cvtdg/u f2,f3
        cvtdg/uc f2,f3
        cvtdg/s f2,f3
        cvtdg/sc f2,f3
        cvtdg/su f2,f3
        cvtdg/suc f2,f3
        cvtgf f2,f3
        cvtgf/c f2,f3
        cvtgf/u f2,f3
        cvtgf/uc f2,f3
        cvtgf/s f2,f3
        cvtgf/sc f2,f3
        cvtgf/su f2,f3
        cvtgf/suc f2,f3
        cvtgd f2,f3
        cvtgd/c f2,f3
        cvtgd/u f2,f3
        cvtgd/uc f2,f3
        cvtgd/s f2,f3
        cvtgd/sc f2,f3
        cvtgd/su f2,f3
        cvtgd/suc f2,f3
        cvtgq f2,f3
        cvtgq/c f2,f3
        cvtgq/v f2,f3
        cvtgq/vc f2,f3
        cvtgq/s f2,f3
        cvtgq/sc f2,f3
        cvtgq/sv f2,f3
        cvtgq/svc f2,f3
        cvtqf f2,f3
        cvtqf/c f2,f3
        cvtqg f2,f3
        cvtqg/c f2,f3
    }
#endif
    return 0;
}
