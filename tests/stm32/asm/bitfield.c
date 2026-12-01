// Cortex-M3 (ARMv7-M) 'bitfield' group: bfc, bfi, sbfx, ssat, ubfx, usat.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xF301 0x0000 0xF301 0x001F 0xF301 0x70C7 0xF329 0x084F 0xF321 0x70C7
// EXPECT_HALFWORDS: 0xF381 0x0000 0xF381 0x001F 0xF381 0x00C8 0xF3A9 0x0890 0xF341 0x0000
// EXPECT_HALFWORDS: 0xF341 0x001F 0xF341 0x70C0 0xF349 0x18C8 0xF3C1 0x0000 0xF3C1 0x001F
// EXPECT_HALFWORDS: 0xF3C1 0x70C0 0xF3C9 0x18C8 0xF361 0x0000 0xF361 0x001F 0xF361 0x70DF
// EXPECT_HALFWORDS: 0xF369 0x184F 0xF36F 0x0000 0xF36F 0x001F 0xF36F 0x70DF 0xF36F 0x184F
int main() {
#if defined(__STM32__)
    asm {
        ssat r0, 1, r1
        ssat r0, 32, r1
        ssat r0, 8, r1, lsl 31
        ssat r8, 16, r9, asr 1
        ssat r0, 8, r1, asr 31
        usat r0, 0, r1
        usat r0, 31, r1
        usat r0, 8, r1, lsl 3
        usat r8, 16, r9, asr 2
        sbfx r0, r1, 0, 1
        sbfx r0, r1, 0, 32
        sbfx r0, r1, 31, 1
        sbfx r8, r9, 7, 9
        ubfx r0, r1, 0, 1
        ubfx r0, r1, 0, 32
        ubfx r0, r1, 31, 1
        ubfx r8, r9, 7, 9
        bfi r0, r1, 0, 1
        bfi r0, r1, 0, 32
        bfi r0, r1, 31, 1
        bfi r8, r9, 5, 11
        bfc r0, 0, 1
        bfc r0, 0, 32
        bfc r0, 31, 1
        bfc r8, 5, 11
    }
#endif
    return 0;
}
