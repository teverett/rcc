// Cortex-M3 (ARMv7-M) 'sync' group: clrex, ldrex, ldrexb, strex, strexb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xE851 0x0F00 0xE851 0x0F01 0xE859 0x8FFF 0xE85D 0x0F00 0xE8D1 0x0F4F
// EXPECT_HALFWORDS: 0xE8D9 0x8F5F 0xE842 0x1000 0xE842 0x1001 0xE84A 0x98FF 0xE8C2 0x1F40
// EXPECT_HALFWORDS: 0xE8CA 0x9F58 0xF3BF 0x8F2F
int main() {
#if defined(__STM32__)
    asm {
        ldrex r0, [r1]
        ldrex r0, [r1+4]
        ldrex r8, [r9+1020]
        ldrex r0, [sp]
        ldrexb r0, [r1]
        ldrexh r8, [r9]
        strex r0, r1, [r2]
        strex r0, r1, [r2+4]
        strex r8, r9, [r10+1020]
        strexb r0, r1, [r2]
        strexh r8, r9, [r10]
        clrex
    }
#endif
    return 0;
}
