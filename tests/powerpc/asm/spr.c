// mfspr/mtspr, the LR/CTR/XER shorthands and the time base.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x7C6802A6 0x7FFFFAA6 0x7C9042A6 0x7C6903A6 0x7FFFFBA6 0x7C9043A6 0x7C6102A6 0x7FE103A6
// EXPECT_WORDS: 0x7C6802A6 0x7FE803A6 0x7C6902A6 0x7FE903A6 0x7C6C42E6 0x7C6D42E6 0x7FED42E6
int main() {
#if defined(__POWERPC__)
    asm {
        mfspr r3,8
        mfspr r31,1023
        mfspr r4,272
        mtspr 9,r3
        mtspr 1023,r31
        mtspr 272,r4
        mfxer r3
        mtxer r31
        mflr r3
        mtlr r31
        mfctr r3
        mtctr r31
        mftb r3
        mftb r3,269
        mftbu r31
    }
#endif
    return 0;
}
