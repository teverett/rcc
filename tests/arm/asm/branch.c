// ARM branches (b/bl/blx/bx/bxj).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xEAFFFFFE 0xEA000000 0xE320F000 0xE320F000 0xE320F000 0xEAFFFFFC
// EXPECT_WORDS: 0xEBFFFFFE 0xEB000000 0xE320F000 0xE320F000 0xEBFFFFFD 0xFA000000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xFAFFFFFD 0xE12FFF12 0xE12FFF1E 0xE12FFF32
// EXPECT_WORDS: 0xE12FFF3E 0xE12FFF22 0xE12FFF2E
int main() {
#if defined(__ARMV7A__)
    asm {
        L0: b L0
        b L1
        nop
        L1:
        L2:
        nop
        nop
        b L2
        L3: bl L3
        bl L4
        nop
        L4:
        L5:
        nop
        bl L5
        blx L6
        nop
        L6:
        L7:
        nop
        blx L7
        bx r2
        bx lr
        blx r2
        blx lr
        bxj r2
        bxj lr
    }
#endif
    return 0;
}
