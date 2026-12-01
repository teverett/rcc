// ARM synchronization (swp/swpb, load/store exclusive, clrex).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1031092 0xE1431092 0xE1921F9F 0xE1D21F9F 0xE1F21F9F 0xE1B42F9F
// EXPECT_WORDS: 0xE1831F92 0xE1C31F92 0xE1E31F92 0xE1A41F92 0xF57FF01F
int main() {
#if defined(__ARMV7A__)
    asm {
        swp r1, r2, [r3]
        swpb r1, r2, [r3]
        ldrex r1, [r2]
        ldrexb r1, [r2]
        ldrexh r1, [r2]
        ldrexd r2, r3, [r4]
        strex r1, r2, [r3]
        strexb r1, r2, [r3]
        strexh r1, r2, [r3]
        strexd r1, r2, r3, [r4]
        clrex
    }
#endif
    return 0;
}
