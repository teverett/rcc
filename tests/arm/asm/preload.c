// ARM preload hints (pld/pldw/pli).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xF5D2F000 0xF5D2F004 0xF552F004 0xF5D2FFFF 0xF7D2F003 0xF752F003
// EXPECT_WORDS: 0xF7D2F103 0xF752F2E3 0xF592F000 0xF592F004 0xF512F004 0xF592FFFF
// EXPECT_WORDS: 0xF792F003 0xF712F003 0xF792F103 0xF712F2E3 0xF4D2F000 0xF4D2F004
// EXPECT_WORDS: 0xF452F004 0xF4D2FFFF 0xF6D2F003 0xF652F003 0xF6D2F103 0xF652F2E3
// EXPECT_WORDS: 0xF5DFF000 0xE320F000 0xE320F000 0xF45FF00C
int main() {
#if defined(__ARMV7A__)
    asm {
        pld [r2]
        pld [r2+4]
        pld [r2-4]
        pld [r2+4095]
        pld [r2+r3]
        pld [r2-r3]
        pld [r2+r3 lsl 2]
        pld [r2-r3 ror 5]
        pldw [r2]
        pldw [r2+4]
        pldw [r2-4]
        pldw [r2+4095]
        pldw [r2+r3]
        pldw [r2-r3]
        pldw [r2+r3 lsl 2]
        pldw [r2-r3 ror 5]
        pli [r2]
        pli [r2+4]
        pli [r2-4]
        pli [r2+4095]
        pli [r2+r3]
        pli [r2-r3]
        pli [r2+r3 lsl 2]
        pli [r2-r3 ror 5]
        pld L24
        nop
        L24:
        L25:
        nop
        pli L25
    }
#endif
    return 0;
}
