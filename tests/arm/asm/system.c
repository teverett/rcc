// ARM exception generation and processor state (svc/bkpt/udf/smc/hvc/eret/cps/setend/srs/rfe).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xEF000000 0xEFFFFFFF 0xEF000012 0xE1200070 0xE12FFF7F 0xE7F000F0
// EXPECT_WORDS: 0xE7FFFFFF 0xE1600070 0xE160007F 0xE1400070 0xE14FFF7F 0xE160006E
// EXPECT_WORDS: 0xF1080100 0xF1080080 0xF1080040 0xF10801C0 0xF10C00C0 0xF10A0090
// EXPECT_WORDS: 0xF10E01DF 0xF1020013 0xF1010200 0xF1010000 0xF84D0513 0xF86D051F
// EXPECT_WORDS: 0xF8120A00 0xF8320A00 0xF8CD0513 0xF8ED051F 0xF8920A00 0xF8B20A00
// EXPECT_WORDS: 0xF94D0513 0xF96D051F 0xF9120A00 0xF9320A00 0xF9CD0513 0xF9ED051F
// EXPECT_WORDS: 0xF9920A00 0xF9B20A00 0xF8CD0510 0xF8920A00
int main() {
#if defined(__ARMV7A__)
    asm {
        svc 0
        svc 0xffffff
        swi 0x12
        bkpt 0
        bkpt 0xffff
        udf 0
        udf 0xffff
        smc 0
        smc 15
        hvc 0
        hvc 0xffff
        eret
        cpsie a
        cpsie i
        cpsie f
        cpsie aif
        cpsid if
        cpsie i, 16
        cpsid aif, 31
        cps 19
        setend be
        setend le
        srsda sp, 19
        srsda wb sp, 31
        rfeda r2
        rfeda wb r2
        srsia sp, 19
        srsia wb sp, 31
        rfeia r2
        rfeia wb r2
        srsdb sp, 19
        srsdb wb sp, 31
        rfedb r2
        rfedb wb r2
        srsib sp, 19
        srsib wb sp, 31
        rfeib r2
        rfeib wb r2
        srs sp, 16
        rfe r2
    }
#endif
    return 0;
}
