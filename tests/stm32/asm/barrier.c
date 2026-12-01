// Cortex-M3 (ARMv7-M) 'barrier' group: dmb, dsb, isb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xF3BF 0x8F5F 0xF3BF 0x8F5F 0xF3BF 0x8F5E 0xF3BF 0x8F5B 0xF3BF 0x8F5A
// EXPECT_HALFWORDS: 0xF3BF 0x8F57 0xF3BF 0x8F56 0xF3BF 0x8F53 0xF3BF 0x8F52 0xF3BF 0x8F50
// EXPECT_HALFWORDS: 0xF3BF 0x8F55 0xF3BF 0x8F4F 0xF3BF 0x8F4F 0xF3BF 0x8F4E 0xF3BF 0x8F4B
// EXPECT_HALFWORDS: 0xF3BF 0x8F4A 0xF3BF 0x8F47 0xF3BF 0x8F46 0xF3BF 0x8F43 0xF3BF 0x8F42
// EXPECT_HALFWORDS: 0xF3BF 0x8F40 0xF3BF 0x8F45 0xF3BF 0x8F6F 0xF3BF 0x8F6F 0xF3BF 0x8F63
int main() {
#if defined(__STM32__)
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
        dmb 0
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
        dsb 0
        dsb 5
        isb
        isb sy
        isb 3
    }
#endif
    return 0;
}
