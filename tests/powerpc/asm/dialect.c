// This backend's own codegen spellings (ldind/stind and friends).
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x80610000 0x93E10000 0x809FFFF8 0x909F000C 0x88650000 0x887F000B 0xA87F000A 0xA0650000
// EXPECT_WORDS: 0x987FFFFF 0xB0650000
int main() {
#if defined(__POWERPC__)
    asm {
        ldind sp,t0
        stind sp,fp
        ldindd fp,t1,-8
        stindd fp,t1,12
        ldindb t2,t0
        ldindb fp,t0,11
        ldindh fp,t0,10
        ldindhu t2,t0
        stindb fp,t0,-1
        stindh t2,t0
    }
#endif
    return 0;
}
