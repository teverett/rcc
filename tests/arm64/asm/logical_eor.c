// AArch64 eor (bitmask immediate, shifted register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD2400041 0xD2401C41 0xD2781C41 0xD2103C41 0xD200F041 0xD201F041
// EXPECT_WORDS: 0xD200E441 0xD200CC41 0xD2009C41 0xD2410041 0xD240F841 0xD27FF841
// EXPECT_WORDS: 0xD2408041 0xD2607C41 0xD27F0441 0xD2431841 0xD274DC41 0xD2008041
// EXPECT_WORDS: 0x52000041 0x52001C41 0x52010041 0x52007841 0x521F7841 0x5200F041
// EXPECT_WORDS: 0x5204CC41 0x52003C41 0x52103C41 0x521E0C41 0x52010441 0xD27CEC5F
// EXPECT_WORDS: 0x521C6C5F 0xCA030041 0x4A030041 0xCA1D03FE 0xCA030441 0xCA03FC41
// EXPECT_WORDS: 0xCA430841 0xCA830C41 0xCAC31041 0xCAC3FC41 0x4A037C41 0x4A437C41
// EXPECT_WORDS: 0x4A830441 0x4AC37C41
int main() {
#if defined(__aarch64__)
    asm {
        eor x1, x2, 0x1
        eor x1, x2, 0xff
        eor x1, x2, 0xff00
        eor x1, x2, 0xffff0000ffff0000
        eor x1, x2, 0x5555555555555555
        eor x1, x2, 0xaaaaaaaaaaaaaaaa
        eor x1, x2, 0x3333333333333333
        eor x1, x2, 0x0f0f0f0f0f0f0f0f
        eor x1, x2, 0x00ff00ff00ff00ff
        eor x1, x2, 0x8000000000000000
        eor x1, x2, 0x7fffffffffffffff
        eor x1, x2, 0xfffffffffffffffe
        eor x1, x2, 0x1ffffffff
        eor x1, x2, 0xffffffff00000000
        eor x1, x2, 0x6
        eor x1, x2, 0xe00000000000000f
        eor x1, x2, 0xfffffffffffff00f
        eor x1, x2, 0x0001000100010001
        eor w1, w2, 0x1
        eor w1, w2, 0xff
        eor w1, w2, 0x80000000
        eor w1, w2, 0x7fffffff
        eor w1, w2, 0xfffffffe
        eor w1, w2, 0x55555555
        eor w1, w2, 0xf0f0f0f0
        eor w1, w2, 0xffff
        eor w1, w2, 0xffff0000
        eor w1, w2, 0x3c
        eor w1, w2, 0x80000001
        eor sp, x2, 0xfffffffffffffff0
        eor wsp, w2, 0xfffffff0
        eor x1, x2, x3
        eor w1, w2, w3
        eor x30, xzr, x29
        eor x1, x2, x3, lsl 1
        eor x1, x2, x3, lsl 63
        eor x1, x2, x3, lsr 2
        eor x1, x2, x3, asr 3
        eor x1, x2, x3, ror 4
        eor x1, x2, x3, ror 63
        eor w1, w2, w3, lsl 31
        eor w1, w2, w3, lsr 31
        eor w1, w2, w3, asr 1
        eor w1, w2, w3, ror 31
    }
#endif
    return 0;
}
