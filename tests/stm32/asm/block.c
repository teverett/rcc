// Cortex-M3 (ARMv7-M) 'block' group: ldm, ldmdb, pop, push, stm, stmdb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xC806 0xCF7F 0xCB01 0xC803 0xCA0E 0xC006 0xC77F 0xC310 0xC003 0xE890
// EXPECT_HALFWORDS: 0x0006 0xE8B0 0x0006 0xE898 0x0201 0xE8B0 0x4002 0xE890 0x8002 0xE891
// EXPECT_HALFWORDS: 0x5FFD 0xE880 0x0006 0xE8A0 0x0006 0xE8A8 0x0201 0xE881 0x5FFD 0xE910
// EXPECT_HALFWORDS: 0x0006 0xE930 0x0006 0xE918 0x4001 0xE900 0x0006 0xE920 0x0006 0xE928
// EXPECT_HALFWORDS: 0x4001 0xE8BD 0x0003 0xE92D 0x0101 0xB401 0xB4FF 0xB510 0xB500 0xBC01
// EXPECT_HALFWORDS: 0xBCFF 0xBD10 0xBD00 0xF84D 0x8D04 0xE92D 0x0101 0xE92D 0x4FF0 0xE92D
// EXPECT_HALFWORDS: 0x0003 0xF84D 0x1D04 0xF85D 0x8B04 0xE8BD 0x0101 0xE8BD 0x8FF0 0xE8BD
// EXPECT_HALFWORDS: 0x0003 0xF85D 0xEB04 0xE8BD 0x4FF0 0xBF08 0xBD01
int main() {
#if defined(__STM32__)
    asm {
        ldm wb r0, r1, r2
        ldmia wb r7, r0-r6
        ldmfd wb r3, r0
        ldm r0, r0, r1
        ldm r2, r1, r2, r3
        stm wb r0, r1, r2
        stmia wb r7, r0-r6
        stmea wb r3, r4
        stm wb r0, r0, r1
        ldm r0, r1, r2
        ldm.w wb r0, r1, r2
        ldm r8, r0, r9
        ldm wb r0, r1, lr
        ldm r0, r1, pc
        ldmia r1, r0, r2-r12, lr
        stm r0, r1, r2
        stm.w wb r0, r1, r2
        stm wb r8, r0, r9
        stmia r1, r0, r2-r12, lr
        ldmdb r0, r1, r2
        ldmdb wb r0, r1, r2
        ldmea r8, r0, lr
        stmdb r0, r1, r2
        stmdb wb r0, r1, r2
        stmfd wb r8, r0, lr
        ldmia wb sp, r0, r1
        stmdb wb sp, r0, r8
        push r0
        push r0-r7
        push r4, lr
        push lr
        pop r0
        pop r0-r7
        pop r4, pc
        pop pc
        push r8
        push r0, r8
        push r4-r11, lr
        push.w r0, r1
        push.w r1
        pop r8
        pop r0, r8
        pop r4-r11, pc
        pop.w r0, r1
        pop lr
        pop r4-r11, lr
        it eq
        popeq r0, pc
    }
#endif
    return 0;
}
