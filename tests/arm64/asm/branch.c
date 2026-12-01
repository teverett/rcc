// AArch64 b/bl/br/blr/ret.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x14000002 0xD503201F 0x14000000 0xD503201F 0x17FFFFFF 0x94000002
// EXPECT_WORDS: 0xD503201F 0x94000000 0xD503201F 0x97FFFFFF 0xD61F0000 0xD61F0200
// EXPECT_WORDS: 0xD61F03C0 0xD61F03E0 0xD63F0000 0xD63F0200 0xD63F03C0 0xD63F03E0
// EXPECT_WORDS: 0xD65F03C0 0xD65F0000 0xD65F03C0 0xD65F03E0
int main() {
#if defined(__aarch64__)
    asm {
        b T0
        nop
        T0:
        T1:
        b T1
        T2:
        nop
        b T2
        bl T3
        nop
        T3:
        T4:
        bl T4
        T5:
        nop
        bl T5
        br x0
        br x16
        br x30
        br xzr
        blr x0
        blr x16
        blr x30
        blr xzr
        ret
        ret x0
        ret x30
        ret xzr
    }
#endif
    return 0;
}
