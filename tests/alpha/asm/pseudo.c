// Alpha standard pseudo-instructions and mnemonic aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x47FF041F 0x2FFE0000 0x5FFF041F 0x47E10403 0x47F91403 0x47FF0403
// EXPECT_WORDS: 0x47E20503 0x43E20123 0x43E20523 0x43E20003 0x44220403 0x44220103
// EXPECT_WORDS: 0x44220903 0x5C210403 0x5C210423 0x5FE10403 0x5FFF0403
int main() {
#if defined(__alpha__)
    asm {
        nop
        unop
        fnop
        mov t0,t2
        mov 200,t2
        clr t2
        not t1,t2
        negl t1,t2
        negq t1,t2
        sextl t1,t2
        or t0,t1,t2
        andnot t0,t1,t2
        xornot t0,t1,t2
        fmov f1,f3
        fneg f1,f3
        fabs f1,f3
        fclr f3
    }
#endif
    return 0;
}
