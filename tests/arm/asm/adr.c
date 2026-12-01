// ARM adr (PC-relative add/sub).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE28F1000 0xE320F000 0xE320F000 0xE24F100C 0xE28F1000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE28F30F8 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE320F000 0xE320F000 0xE320F000 0xE320F000
int main() {
#if defined(__ARMV7A__)
    asm {
        adr r1, L0
        nop
        L0:
        L1:
        nop
        adr r1, L1
        adr r1, L2
        nop
        L2:
        nop
        adr r3, L3
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        L3:
    }
#endif
    return 0;
}
