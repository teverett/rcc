// ARM media signed multiplies and sum of absolute differences.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE7014312 0xE7014332 0xE7014352 0xE7014372 0xE7514312 0xE7514332
// EXPECT_WORDS: 0xE75143D2 0xE75143F2 0xE7814312 0xE701F312 0xE701F332 0xE701F352
// EXPECT_WORDS: 0xE701F372 0xE751F312 0xE751F332 0xE781F312 0xE7421413 0xE7421433
// EXPECT_WORDS: 0xE7421453 0xE7421473
int main() {
#if defined(__ARMV7A__)
    asm {
        smlad r1, r2, r3, r4
        smladx r1, r2, r3, r4
        smlsd r1, r2, r3, r4
        smlsdx r1, r2, r3, r4
        smmla r1, r2, r3, r4
        smmlar r1, r2, r3, r4
        smmls r1, r2, r3, r4
        smmlsr r1, r2, r3, r4
        usada8 r1, r2, r3, r4
        smuad r1, r2, r3
        smuadx r1, r2, r3
        smusd r1, r2, r3
        smusdx r1, r2, r3
        smmul r1, r2, r3
        smmulr r1, r2, r3
        usad8 r1, r2, r3
        smlald r1, r2, r3, r4
        smlaldx r1, r2, r3, r4
        smlsld r1, r2, r3, r4
        smlsldx r1, r2, r3, r4
    }
#endif
    return 0;
}
