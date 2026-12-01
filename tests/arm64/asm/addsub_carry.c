// AArch64 add/subtract with carry.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9A030041 0x1A030041 0x9A1E03E0 0x1A0003FE 0xBA030041 0x3A030041
// EXPECT_WORDS: 0xBA1E03E0 0x3A0003FE 0xDA030041 0x5A030041 0xDA1E03E0 0x5A0003FE
// EXPECT_WORDS: 0xFA030041 0x7A030041 0xFA1E03E0 0x7A0003FE 0xDA0203E1 0x5A0203E1
// EXPECT_WORDS: 0xDA1E03E0 0xFA0203E1 0x7A0203E1 0xFA1E03E0
int main() {
#if defined(__aarch64__)
    asm {
        adc x1, x2, x3
        adc w1, w2, w3
        adc x0, xzr, x30
        adc w30, wzr, w0
        adcs x1, x2, x3
        adcs w1, w2, w3
        adcs x0, xzr, x30
        adcs w30, wzr, w0
        sbc x1, x2, x3
        sbc w1, w2, w3
        sbc x0, xzr, x30
        sbc w30, wzr, w0
        sbcs x1, x2, x3
        sbcs w1, w2, w3
        sbcs x0, xzr, x30
        sbcs w30, wzr, w0
        ngc x1, x2
        ngc w1, w2
        ngc x0, x30
        ngcs x1, x2
        ngcs w1, w2
        ngcs x0, x30
    }
#endif
    return 0;
}
