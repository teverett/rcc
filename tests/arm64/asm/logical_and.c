// AArch64 and (bitmask immediate, shifted register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x92400041 0x92401C41 0x92781C41 0x92103C41 0x9200F041 0x9201F041
// EXPECT_WORDS: 0x9200E441 0x9200CC41 0x92009C41 0x92410041 0x9240F841 0x927FF841
// EXPECT_WORDS: 0x92408041 0x92607C41 0x927F0441 0x92431841 0x9274DC41 0x92008041
// EXPECT_WORDS: 0x12000041 0x12001C41 0x12010041 0x12007841 0x121F7841 0x1200F041
// EXPECT_WORDS: 0x1204CC41 0x12003C41 0x12103C41 0x121E0C41 0x12010441 0x927CEC5F
// EXPECT_WORDS: 0x121C6C5F 0x8A030041 0x0A030041 0x8A1D03FE 0x8A030441 0x8A03FC41
// EXPECT_WORDS: 0x8A430841 0x8A830C41 0x8AC31041 0x8AC3FC41 0x0A037C41 0x0A437C41
// EXPECT_WORDS: 0x0A830441 0x0AC37C41
int main() {
#if defined(__aarch64__)
    asm {
        and x1, x2, 0x1
        and x1, x2, 0xff
        and x1, x2, 0xff00
        and x1, x2, 0xffff0000ffff0000
        and x1, x2, 0x5555555555555555
        and x1, x2, 0xaaaaaaaaaaaaaaaa
        and x1, x2, 0x3333333333333333
        and x1, x2, 0x0f0f0f0f0f0f0f0f
        and x1, x2, 0x00ff00ff00ff00ff
        and x1, x2, 0x8000000000000000
        and x1, x2, 0x7fffffffffffffff
        and x1, x2, 0xfffffffffffffffe
        and x1, x2, 0x1ffffffff
        and x1, x2, 0xffffffff00000000
        and x1, x2, 0x6
        and x1, x2, 0xe00000000000000f
        and x1, x2, 0xfffffffffffff00f
        and x1, x2, 0x0001000100010001
        and w1, w2, 0x1
        and w1, w2, 0xff
        and w1, w2, 0x80000000
        and w1, w2, 0x7fffffff
        and w1, w2, 0xfffffffe
        and w1, w2, 0x55555555
        and w1, w2, 0xf0f0f0f0
        and w1, w2, 0xffff
        and w1, w2, 0xffff0000
        and w1, w2, 0x3c
        and w1, w2, 0x80000001
        and sp, x2, 0xfffffffffffffff0
        and wsp, w2, 0xfffffff0
        and x1, x2, x3
        and w1, w2, w3
        and x30, xzr, x29
        and x1, x2, x3, lsl 1
        and x1, x2, x3, lsl 63
        and x1, x2, x3, lsr 2
        and x1, x2, x3, asr 3
        and x1, x2, x3, ror 4
        and x1, x2, x3, ror 63
        and w1, w2, w3, lsl 31
        and w1, w2, w3, lsr 31
        and w1, w2, w3, asr 1
        and w1, w2, w3, ror 31
    }
#endif
    return 0;
}
