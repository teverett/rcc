// ARM unprivileged loads and stores (ldrt/strt/ldrbt/strbt).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE4B21004 0xE4321004 0xE4B21000 0xE6B21003 0xE6321103 0xE4A21004
// EXPECT_WORDS: 0xE4221004 0xE4A21000 0xE6A21003 0xE6221103 0xE4F21004 0xE4721004
// EXPECT_WORDS: 0xE4F21000 0xE6F21003 0xE6721103 0xE4E21004 0xE4621004 0xE4E21000
// EXPECT_WORDS: 0xE6E21003 0xE6621103
int main() {
#if defined(__ARMV7A__)
    asm {
        ldrt r1, [r2], 4
        ldrt r1, [r2], -4
        ldrt r1, [r2]
        ldrt r1, [r2], r3
        ldrt r1, [r2], -r3, lsl 2
        strt r1, [r2], 4
        strt r1, [r2], -4
        strt r1, [r2]
        strt r1, [r2], r3
        strt r1, [r2], -r3, lsl 2
        ldrbt r1, [r2], 4
        ldrbt r1, [r2], -4
        ldrbt r1, [r2]
        ldrbt r1, [r2], r3
        ldrbt r1, [r2], -r3, lsl 2
        strbt r1, [r2], 4
        strbt r1, [r2], -4
        strbt r1, [r2]
        strbt r1, [r2], r3
        strbt r1, [r2], -r3, lsl 2
    }
#endif
    return 0;
}
