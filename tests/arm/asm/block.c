// ARM block transfers (ldm/stm, every addressing mode and alias, push/pop).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE812000A 0xE832003A 0xE8524003 0xE812000A 0xE832003A 0xE8524003
// EXPECT_WORDS: 0xE892000A 0xE8B2003A 0xE8D24003 0xE892000A 0xE8B2003A 0xE8D24003
// EXPECT_WORDS: 0xE892000A 0xE8B2003A 0xE8D24003 0xE912000A 0xE932003A 0xE9524003
// EXPECT_WORDS: 0xE912000A 0xE932003A 0xE9524003 0xE992000A 0xE9B2003A 0xE9D24003
// EXPECT_WORDS: 0xE992000A 0xE9B2003A 0xE9D24003 0xE802000A 0xE822003A 0xE8424003
// EXPECT_WORDS: 0xE802000A 0xE822003A 0xE8424003 0xE882000A 0xE8A2003A 0xE8C24003
// EXPECT_WORDS: 0xE882000A 0xE8A2003A 0xE8C24003 0xE882000A 0xE8A2003A 0xE8C24003
// EXPECT_WORDS: 0xE902000A 0xE922003A 0xE9424003 0xE902000A 0xE922003A 0xE9424003
// EXPECT_WORDS: 0xE982000A 0xE9A2003A 0xE9C24003 0xE982000A 0xE9A2003A 0xE9C24003
// EXPECT_WORDS: 0xE8905FFF 0xE8FD8001 0xE8BD8FF0 0xE92D4FF0 0xE92D4FF0 0xE92D0003
// EXPECT_WORDS: 0xE52D0004 0xE52DE004 0xE8BD8FF0 0xE8BD0003 0xE49D0004 0xE49DF004
int main() {
#if defined(__ARMV7A__)
    asm {
        ldmda r2, r1, r3
        ldmda wb r2, r1, r3-r5
        ldmda r2, r0, r1, lr, user
        ldmfa r2, r1, r3
        ldmfa wb r2, r1, r3-r5
        ldmfa r2, r0, r1, lr, user
        ldm r2, r1, r3
        ldm wb r2, r1, r3-r5
        ldm r2, r0, r1, lr, user
        ldmia r2, r1, r3
        ldmia wb r2, r1, r3-r5
        ldmia r2, r0, r1, lr, user
        ldmfd r2, r1, r3
        ldmfd wb r2, r1, r3-r5
        ldmfd r2, r0, r1, lr, user
        ldmdb r2, r1, r3
        ldmdb wb r2, r1, r3-r5
        ldmdb r2, r0, r1, lr, user
        ldmea r2, r1, r3
        ldmea wb r2, r1, r3-r5
        ldmea r2, r0, r1, lr, user
        ldmib r2, r1, r3
        ldmib wb r2, r1, r3-r5
        ldmib r2, r0, r1, lr, user
        ldmed r2, r1, r3
        ldmed wb r2, r1, r3-r5
        ldmed r2, r0, r1, lr, user
        stmda r2, r1, r3
        stmda wb r2, r1, r3-r5
        stmda r2, r0, r1, lr, user
        stmed r2, r1, r3
        stmed wb r2, r1, r3-r5
        stmed r2, r0, r1, lr, user
        stm r2, r1, r3
        stm wb r2, r1, r3-r5
        stm r2, r0, r1, lr, user
        stmia r2, r1, r3
        stmia wb r2, r1, r3-r5
        stmia r2, r0, r1, lr, user
        stmea r2, r1, r3
        stmea wb r2, r1, r3-r5
        stmea r2, r0, r1, lr, user
        stmdb r2, r1, r3
        stmdb wb r2, r1, r3-r5
        stmdb r2, r0, r1, lr, user
        stmfd r2, r1, r3
        stmfd wb r2, r1, r3-r5
        stmfd r2, r0, r1, lr, user
        stmib r2, r1, r3
        stmib wb r2, r1, r3-r5
        stmib r2, r0, r1, lr, user
        stmfa r2, r1, r3
        stmfa wb r2, r1, r3-r5
        stmfa r2, r0, r1, lr, user
        ldm r0, r0-r12, lr
        ldmia wb sp, r0, pc, user
        ldmfd wb sp, r4-r11, pc
        stmdb wb sp, r4-r11, lr
        push r4-r11, lr
        push r0, r1
        push r0
        push lr
        pop r4-r11, pc
        pop r0, r1
        pop r0
        pop pc
    }
#endif
    return 0;
}
