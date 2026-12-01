// Condition register logical instructions and the CR/XER moves.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x4C221A02 0x4FE08A02 0x4C221902 0x4FE08902 0x4C221A42 0x4FE08A42 0x4C2219C2 0x4FE089C2
// EXPECT_WORDS: 0x4C221842 0x4FE08842 0x4C221B82 0x4FE08B82 0x4C221B42 0x4FE08B42 0x4C221982 0x4FE08982
// EXPECT_WORDS: 0x4C631A42 0x4C631982 0x4C3EF382 0x4C3EF042 0x4C9C0000 0x4F800000 0x7C000400 0x7E800400
// EXPECT_WORDS: 0x7C600026 0x7FE00026 0x7C6FF120 0x7FE01120 0x7C6FF120
int main() {
#if defined(__POWERPC__)
    asm {
        crand 1,2,3
        crand 31,0,17
        crandc 1,2,3
        crandc 31,0,17
        creqv 1,2,3
        creqv 31,0,17
        crnand 1,2,3
        crnand 31,0,17
        crnor 1,2,3
        crnor 31,0,17
        cror 1,2,3
        cror 31,0,17
        crorc 1,2,3
        crorc 31,0,17
        crxor 1,2,3
        crxor 31,0,17
        crset 3
        crclr 3
        crmove 1,30
        crnot 1,30
        mcrf cr1,cr7
        mcrf cr7,cr0
        mcrxr cr0
        mcrxr cr5
        mfcr r3
        mfcr r31
        mtcrf 255,r3
        mtcrf 1,r31
        mtcr r3
    }
#endif
    return 0;
}
