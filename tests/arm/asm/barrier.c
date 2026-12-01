// ARM memory barriers (dmb/dsb/isb).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xF57FF05F 0xF57FF05F 0xF57FF05E 0xF57FF05B 0xF57FF05A 0xF57FF057
// EXPECT_WORDS: 0xF57FF056 0xF57FF053 0xF57FF052 0xF57FF055 0xF57FF04F 0xF57FF04F
// EXPECT_WORDS: 0xF57FF04E 0xF57FF04B 0xF57FF04A 0xF57FF047 0xF57FF046 0xF57FF043
// EXPECT_WORDS: 0xF57FF042 0xF57FF045 0xF57FF06F 0xF57FF06F 0xF57FF063
int main() {
#if defined(__ARMV7A__)
    asm {
        dmb
        dmb sy
        dmb st
        dmb ish
        dmb ishst
        dmb nsh
        dmb nshst
        dmb osh
        dmb oshst
        dmb 5
        dsb
        dsb sy
        dsb st
        dsb ish
        dsb ishst
        dsb nsh
        dsb nshst
        dsb osh
        dsb oshst
        dsb 5
        isb
        isb sy
        isb 3
    }
#endif
    return 0;
}
