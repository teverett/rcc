// Cortex-M3 (ARMv7-M) 'dp_mvn' group: mvn, mvns.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x43C8 0xBF08 0x43DA 0xEA6F 0x0001 0xEA6F 0x0809 0xEA7F 0x0809 0xEA6F
// EXPECT_HALFWORDS: 0x1001 0xEA6F 0x0031 0xF06F 0x0005 0xF46F 0x7080 0xF07F 0x20AB 0xF06F
// EXPECT_HALFWORDS: 0x4900 0xF04F 0x000F
int main() {
#if defined(__STM32__)
    asm {
        mvns r0, r1
        it eq
        mvneq r2, r3
        mvn r0, r1
        mvn r8, r9
        mvns r8, r9
        mvn r0, r1, lsl 4
        mvn r0, r1, rrx
        mvn r0, 5
        mvn r0, 256
        mvns r0, 0xab00ab00
        mvn r9, 0x80000000
        mvn r0, 0xfffffff0
    }
#endif
    return 0;
}
