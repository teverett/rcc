// AArch64 ands/tst (bitmask immediate, shifted register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF2400041 0xF2401C41 0xF2781C41 0xF2103C41 0xF200F041 0xF201F041
// EXPECT_WORDS: 0xF200E441 0xF200CC41 0xF2009C41 0xF2410041 0xF240F841 0xF27FF841
// EXPECT_WORDS: 0xF2408041 0xF2607C41 0xF27F0441 0xF2431841 0xF274DC41 0xF2008041
// EXPECT_WORDS: 0x72000041 0x72001C41 0x72010041 0x72007841 0x721F7841 0x7200F041
// EXPECT_WORDS: 0x7204CC41 0x72003C41 0x72103C41 0x721E0C41 0x72010441 0xF240003F
// EXPECT_WORDS: 0xF241003F 0xF2401C3F 0x7200003F 0x7201003F 0x72181C3F 0xEA030041
// EXPECT_WORDS: 0x6A030041 0xEA1D03FE 0xEA030441 0xEA03FC41 0xEA430841 0xEA830C41
// EXPECT_WORDS: 0xEAC31041 0xEAC3FC41 0x6A037C41 0x6A437C41 0x6A830441 0x6AC37C41
// EXPECT_WORDS: 0xEA02003F 0x6A02003F 0xEAC2143F 0x6A027C3F 0xEA82FC3F
int main() {
#if defined(__aarch64__)
    asm {
        ands x1, x2, 0x1
        ands x1, x2, 0xff
        ands x1, x2, 0xff00
        ands x1, x2, 0xffff0000ffff0000
        ands x1, x2, 0x5555555555555555
        ands x1, x2, 0xaaaaaaaaaaaaaaaa
        ands x1, x2, 0x3333333333333333
        ands x1, x2, 0x0f0f0f0f0f0f0f0f
        ands x1, x2, 0x00ff00ff00ff00ff
        ands x1, x2, 0x8000000000000000
        ands x1, x2, 0x7fffffffffffffff
        ands x1, x2, 0xfffffffffffffffe
        ands x1, x2, 0x1ffffffff
        ands x1, x2, 0xffffffff00000000
        ands x1, x2, 0x6
        ands x1, x2, 0xe00000000000000f
        ands x1, x2, 0xfffffffffffff00f
        ands x1, x2, 0x0001000100010001
        ands w1, w2, 0x1
        ands w1, w2, 0xff
        ands w1, w2, 0x80000000
        ands w1, w2, 0x7fffffff
        ands w1, w2, 0xfffffffe
        ands w1, w2, 0x55555555
        ands w1, w2, 0xf0f0f0f0
        ands w1, w2, 0xffff
        ands w1, w2, 0xffff0000
        ands w1, w2, 0x3c
        ands w1, w2, 0x80000001
        tst x1, 0x1
        tst x1, 0x8000000000000000
        tst x1, 0xff
        tst w1, 0x1
        tst w1, 0x80000000
        tst w1, 0xff00
        ands x1, x2, x3
        ands w1, w2, w3
        ands x30, xzr, x29
        ands x1, x2, x3, lsl 1
        ands x1, x2, x3, lsl 63
        ands x1, x2, x3, lsr 2
        ands x1, x2, x3, asr 3
        ands x1, x2, x3, ror 4
        ands x1, x2, x3, ror 63
        ands w1, w2, w3, lsl 31
        ands w1, w2, w3, lsr 31
        ands w1, w2, w3, asr 1
        ands w1, w2, w3, ror 31
        tst x1, x2
        tst w1, w2
        tst x1, x2, ror 5
        tst w1, w2, lsl 31
        tst x1, x2, asr 63
    }
#endif
    return 0;
}
