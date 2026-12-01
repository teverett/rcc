// Cortex-M3 (ARMv7-M) 'table_branch' group: tbb, tbh.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xE8D0 0xF001 0xE8DF 0xF002 0xE8D0 0xF011 0xE8D8 0xF019 0xBF08 0xE8D0
// EXPECT_HALFWORDS: 0xF001
int main() {
#if defined(__STM32__)
    asm {
        tbb [r0+r1]
        tbb [pc+r2]
        tbh [r0+r1 lsl 1]
        tbh [r8+r9 lsl 1]
        it eq
        tbbeq [r0+r1]
    }
#endif
    return 0;
}
