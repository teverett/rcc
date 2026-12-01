// Cortex-M3 (ARMv7-M) 'reverse' group: clz, rbit, rev, rev16, revsh.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xBA08 0xBA37 0xFA99 0xF889 0xFA91 0xF081 0xBA48 0xBA77 0xFA99 0xF899
// EXPECT_HALFWORDS: 0xFA91 0xF091 0xBAC8 0xBAF7 0xFA99 0xF8B9 0xFA91 0xF0B1 0xFA91 0xF0A1
// EXPECT_HALFWORDS: 0xFA99 0xF8A9 0xFAB1 0xF081 0xFAB9 0xF889
int main() {
#if defined(__STM32__)
    asm {
        rev r0, r1
        rev r7, r6
        rev r8, r9
        rev.w r0, r1
        rev16 r0, r1
        rev16 r7, r6
        rev16 r8, r9
        rev16.w r0, r1
        revsh r0, r1
        revsh r7, r6
        revsh r8, r9
        revsh.w r0, r1
        rbit r0, r1
        rbit r8, r9
        clz r0, r1
        clz r8, r9
    }
#endif
    return 0;
}
