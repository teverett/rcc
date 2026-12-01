// Alpha opcode 0x13 integer multiply.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x4C220003 0x4C3FF003 0x4C220403 0x4C3FF403 0x4C220603 0x4C3FF603
// EXPECT_WORDS: 0x4C220803 0x4C3FF803 0x4C220C03 0x4C3FFC03
int main() {
#if defined(__alpha__)
    asm {
        mull t0,t1,t2
        mull t0,255,t2
        mulq t0,t1,t2
        mulq t0,255,t2
        umulh t0,t1,t2
        umulh t0,255,t2
        mull/v t0,t1,t2
        mull/v t0,255,t2
        mulq/v t0,t1,t2
        mulq/v t0,255,t2
    }
#endif
    return 0;
}
