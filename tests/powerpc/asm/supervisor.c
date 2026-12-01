// Supervisor (OEA) instructions: rfi, MSR, segment registers, dcbi and the TLB.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x4C000064 0x7C6000A6 0x7FE00124 0x7C6004A6 0x7FEF04A6 0x7C6F01A4 0x7FE001A4 0x7C602526
// EXPECT_WORDS: 0x7C6021E4 0x7C0323AC 0x7C001A64 0x7C00046C 0x7C0002E4
int main() {
#if defined(__POWERPC__)
    asm {
        rfi
        mfmsr r3
        mtmsr r31
        mfsr r3,0
        mfsr r31,15
        mtsr 15,r3
        mtsr 0,r31
        mfsrin r3,r4
        mtsrin r3,r4
        dcbi r3,r4
        tlbie r3
        tlbsync
        tlbia
    }
#endif
    return 0;
}
