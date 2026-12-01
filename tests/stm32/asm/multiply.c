// Cortex-M3 (ARMv7-M) 'multiply' group: mla, mls, mul, muls.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4348 0x4348 0x4348 0x4377 0xBF08 0x435A 0xFB01 0xF002 0xFB09 0xF80A
// EXPECT_HALFWORDS: 0xFB01 0xF000 0xFB01 0x3002 0xFB09 0xB80A 0xFB01 0x3012 0xFB0E 0x2C11
int main() {
#if defined(__STM32__)
    asm {
        muls r0, r1, r0
        muls r0, r0, r1
        muls r0, r1
        muls r7, r6, r7
        it eq
        muleq r2, r3, r2
        mul r0, r1, r2
        mul r8, r9, r10
        mul r0, r1
        mla r0, r1, r2, r3
        mla r8, r9, r10, r11
        mls r0, r1, r2, r3
        mls r12, lr, r1, r2
    }
#endif
    return 0;
}
