// AArch64 orr (bitmask immediate, shifted register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xB2400041 0xB2401C41 0xB2781C41 0xB2103C41 0xB200F041 0xB201F041
// EXPECT_WORDS: 0xB200E441 0xB200CC41 0xB2009C41 0xB2410041 0xB240F841 0xB27FF841
// EXPECT_WORDS: 0xB2408041 0xB2607C41 0xB27F0441 0xB2431841 0xB274DC41 0xB2008041
// EXPECT_WORDS: 0x32000041 0x32001C41 0x32010041 0x32007841 0x321F7841 0x3200F041
// EXPECT_WORDS: 0x3204CC41 0x32003C41 0x32103C41 0x321E0C41 0x32010441 0xB27CEC5F
// EXPECT_WORDS: 0x321C6C5F 0xAA030041 0x2A030041 0xAA1D03FE 0xAA030441 0xAA03FC41
// EXPECT_WORDS: 0xAA430841 0xAA830C41 0xAAC31041 0xAAC3FC41 0x2A037C41 0x2A437C41
// EXPECT_WORDS: 0x2A830441 0x2AC37C41
int main() {
#if defined(__aarch64__)
    asm {
        orr x1, x2, 0x1
        orr x1, x2, 0xff
        orr x1, x2, 0xff00
        orr x1, x2, 0xffff0000ffff0000
        orr x1, x2, 0x5555555555555555
        orr x1, x2, 0xaaaaaaaaaaaaaaaa
        orr x1, x2, 0x3333333333333333
        orr x1, x2, 0x0f0f0f0f0f0f0f0f
        orr x1, x2, 0x00ff00ff00ff00ff
        orr x1, x2, 0x8000000000000000
        orr x1, x2, 0x7fffffffffffffff
        orr x1, x2, 0xfffffffffffffffe
        orr x1, x2, 0x1ffffffff
        orr x1, x2, 0xffffffff00000000
        orr x1, x2, 0x6
        orr x1, x2, 0xe00000000000000f
        orr x1, x2, 0xfffffffffffff00f
        orr x1, x2, 0x0001000100010001
        orr w1, w2, 0x1
        orr w1, w2, 0xff
        orr w1, w2, 0x80000000
        orr w1, w2, 0x7fffffff
        orr w1, w2, 0xfffffffe
        orr w1, w2, 0x55555555
        orr w1, w2, 0xf0f0f0f0
        orr w1, w2, 0xffff
        orr w1, w2, 0xffff0000
        orr w1, w2, 0x3c
        orr w1, w2, 0x80000001
        orr sp, x2, 0xfffffffffffffff0
        orr wsp, w2, 0xfffffff0
        orr x1, x2, x3
        orr w1, w2, w3
        orr x30, xzr, x29
        orr x1, x2, x3, lsl 1
        orr x1, x2, x3, lsl 63
        orr x1, x2, x3, lsr 2
        orr x1, x2, x3, asr 3
        orr x1, x2, x3, ror 4
        orr x1, x2, x3, ror 63
        orr w1, w2, w3, lsl 31
        orr w1, w2, w3, lsr 31
        orr w1, w2, w3, asr 1
        orr w1, w2, w3, ror 31
    }
#endif
    return 0;
}
