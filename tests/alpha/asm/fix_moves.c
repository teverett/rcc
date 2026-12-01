// Alpha FIX integer<->floating-point register moves.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x503F0082 0x503F0282 0x503F0482 0x703F0E03 0x703F0F03
int main() {
#if defined(__alpha__)
    asm {
        itofs t0,f2
        itoff t0,f2
        itoft t0,f2
        ftoit f1,t2
        ftois f1,t2
    }
#endif
    return 0;
}
