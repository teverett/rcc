// Alpha call_pal and the architected PALcode instruction names.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x00000083 0x00000000 0x000000BF 0x00000000 0x00000002 0x00000080
// EXPECT_WORDS: 0x00000081 0x00000086 0x0000009E 0x0000009F 0x000000AA
int main() {
#if defined(__alpha__)
    asm {
        call_pal 0x83
        call_pal 0
        call_pal 0xBF
        halt
        draina
        bpt
        bugchk
        imb
        rduniq
        wruniq
        gentrap
    }
#endif
    return 0;
}
