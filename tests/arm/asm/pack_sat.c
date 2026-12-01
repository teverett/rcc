// ARM pack halfword and saturate (pkhbt/pkhtb/ssat/usat/ssat16/usat16).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE6821013 0xE6821093 0xE6821F93 0xE68210D3 0xE6821053 0xE6831012
// EXPECT_WORDS: 0xE6A01012 0xE6BF1012 0xE6A71F92 0xE6A710D2 0xE6A71052 0xE6E01012
// EXPECT_WORDS: 0xE6FF1212 0xE6E71052 0xE6A01F32 0xE6AF1F32 0xE6E01F32 0xE6EF1F32
int main() {
#if defined(__ARMV7A__)
    asm {
        pkhbt r1, r2, r3
        pkhbt r1, r2, r3, lsl 1
        pkhbt r1, r2, r3, lsl 31
        pkhtb r1, r2, r3, asr 1
        pkhtb r1, r2, r3, asr 32
        pkhtb r1, r2, r3
        ssat r1, 1, r2
        ssat r1, 32, r2
        ssat r1, 8, r2, lsl 31
        ssat r1, 8, r2, asr 1
        ssat r1, 8, r2, asr 32
        usat r1, 0, r2
        usat r1, 31, r2, lsl 4
        usat r1, 7, r2, asr 32
        ssat16 r1, 1, r2
        ssat16 r1, 16, r2
        usat16 r1, 0, r2
        usat16 r1, 15, r2
    }
#endif
    return 0;
}
