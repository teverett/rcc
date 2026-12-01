// ARM shift aliases of mov (lsl/lsr/asr/ror/rrx).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1A01002 0xE1A01082 0xE1A01F82 0xE1A01412 0xE1B01412 0xE1B01F82
// EXPECT_WORDS: 0xE1A010A2 0xE1A01022 0xE1A01432 0xE1B01432 0xE1B01022 0xE1A010C2
// EXPECT_WORDS: 0xE1A01042 0xE1A01452 0xE1B01452 0xE1B01042 0xE1A010E2 0xE1A01FE2
// EXPECT_WORDS: 0xE1A01472 0xE1B01472 0xE1B01FE2 0xE1A01062 0xE1B01062
int main() {
#if defined(__ARMV7A__)
    asm {
        lsl r1, r2, 0
        lsl r1, r2, 1
        lsl r1, r2, 31
        lsl r1, r2, r4
        lsls r1, r2, r4
        lsls r1, r2, 31
        lsr r1, r2, 1
        lsr r1, r2, 32
        lsr r1, r2, r4
        lsrs r1, r2, r4
        lsrs r1, r2, 32
        asr r1, r2, 1
        asr r1, r2, 32
        asr r1, r2, r4
        asrs r1, r2, r4
        asrs r1, r2, 32
        ror r1, r2, 1
        ror r1, r2, 31
        ror r1, r2, r4
        rors r1, r2, r4
        rors r1, r2, 31
        rrx r1, r2
        rrxs r1, r2
    }
#endif
    return 0;
}
