// Cortex-M3 (ARMv7-M) 'ldst_dual' group: ldrd, strd.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xE9D2 0x0100 0xE9D2 0x01FF 0xE952 0x01FF 0xE9D3 0x0202 0xE9DD 0x8C01
// EXPECT_HALFWORDS: 0xE9F2 0x0102 0xE972 0x0102 0xE8F2 0x0102 0xE872 0x01FF 0xE9C2 0x0100
// EXPECT_HALFWORDS: 0xE9C2 0x01FF 0xE942 0x01FF 0xE9C3 0x0202 0xE9CD 0x8C01 0xE9E2 0x0102
// EXPECT_HALFWORDS: 0xE962 0x0102 0xE8E2 0x0102 0xE862 0x01FF
int main() {
#if defined(__STM32__)
    asm {
        ldrd r0, r1, [r2]
        ldrd r0, r1, [r2+1020]
        ldrd r0, r1, [r2-1020]
        ldrd r0, r2, [r3+8]
        ldrd r8, r12, [sp+4]
        ldrd r0, r1, wb [r2+8]
        ldrd r0, r1, wb [r2-8]
        ldrd r0, r1, [r2], 8
        ldrd r0, r1, [r2], -1020
        strd r0, r1, [r2]
        strd r0, r1, [r2+1020]
        strd r0, r1, [r2-1020]
        strd r0, r2, [r3+8]
        strd r8, r12, [sp+4]
        strd r0, r1, wb [r2+8]
        strd r0, r1, wb [r2-8]
        strd r0, r1, [r2], 8
        strd r0, r1, [r2], -1020
    }
#endif
    return 0;
}
