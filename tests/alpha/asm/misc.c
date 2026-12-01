// Alpha opcode 0x18 memory-function instructions (barriers, prefetch, rpcc, rc/rs).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x63FF0000 0x63FF0400 0x63FF4000 0x63FF4400 0x63E28000 0x63E2A000
// EXPECT_WORDS: 0x63E2E800 0x63E2F800 0x63E2FC00 0x603FC000 0x603FE000 0x603FF000
int main() {
#if defined(__alpha__)
    asm {
        trapb
        excb
        mb
        wmb
        fetch 0(t1)
        fetch_m 0(t1)
        ecb (t1)
        wh64 (t1)
        wh64en (t1)
        rpcc t0
        rc t0
        rs t0
    }
#endif
    return 0;
}
