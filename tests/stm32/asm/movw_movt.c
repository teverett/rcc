// Cortex-M3 (ARMv7-M) 'movw_movt' group: movt, movw.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xF240 0x0000 0xF241 0x2134 0xF64F 0x7CFF 0xF248 0x0E01 0xF2C0 0x0000
// EXPECT_HALFWORDS: 0xF2C1 0x2134 0xF6CF 0x7CFF 0xF2C8 0x0E01 0xBF04 0xF240 0x0001 0xF2C0
// EXPECT_HALFWORDS: 0x0002
int main() {
#if defined(__STM32__)
    asm {
        movw r0, 0
        movw r1, 0x1234
        movw r12, 0xffff
        movw lr, 0x8001
        movt r0, 0
        movt r1, 0x1234
        movt r12, 0xffff
        movt lr, 0x8001
        itt eq
        movweq r0, 1
        movteq r0, 2
    }
#endif
    return 0;
}
