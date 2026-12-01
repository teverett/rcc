// ARM data-processing compares and tests (tst/teq/cmp/cmn).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3120000 0xE31200FF 0xE31204FF 0xE1120003 0xE1120283 0xE1120023
// EXPECT_WORDS: 0xE11203C3 0xE11204E3 0xE1120063 0xE1120413 0xE1120433 0xE1120453
// EXPECT_WORDS: 0xE1120473 0xE3320000 0xE33200FF 0xE33204FF 0xE1320003 0xE1320283
// EXPECT_WORDS: 0xE1320023 0xE13203C3 0xE13204E3 0xE1320063 0xE1320413 0xE1320433
// EXPECT_WORDS: 0xE1320453 0xE1320473 0xE3520000 0xE35200FF 0xE35204FF 0xE1520003
// EXPECT_WORDS: 0xE1520283 0xE1520023 0xE15203C3 0xE15204E3 0xE1520063 0xE1520413
// EXPECT_WORDS: 0xE1520433 0xE1520453 0xE1520473 0xE3720000 0xE37200FF 0xE37204FF
// EXPECT_WORDS: 0xE1720003 0xE1720283 0xE1720023 0xE17203C3 0xE17204E3 0xE1720063
// EXPECT_WORDS: 0xE1720413 0xE1720433 0xE1720453 0xE1720473
int main() {
#if defined(__ARMV7A__)
    asm {
        tst r2, 0
        tst r2, 255
        tst r2, 0xff000000
        tst r2, r3
        tst r2, r3, lsl 5
        tst r2, r3, lsr 32
        tst r2, r3, asr 7
        tst r2, r3, ror 9
        tst r2, r3, rrx
        tst r2, r3, lsl r4
        tst r2, r3, lsr r4
        tst r2, r3, asr r4
        tst r2, r3, ror r4
        teq r2, 0
        teq r2, 255
        teq r2, 0xff000000
        teq r2, r3
        teq r2, r3, lsl 5
        teq r2, r3, lsr 32
        teq r2, r3, asr 7
        teq r2, r3, ror 9
        teq r2, r3, rrx
        teq r2, r3, lsl r4
        teq r2, r3, lsr r4
        teq r2, r3, asr r4
        teq r2, r3, ror r4
        cmp r2, 0
        cmp r2, 255
        cmp r2, 0xff000000
        cmp r2, r3
        cmp r2, r3, lsl 5
        cmp r2, r3, lsr 32
        cmp r2, r3, asr 7
        cmp r2, r3, ror 9
        cmp r2, r3, rrx
        cmp r2, r3, lsl r4
        cmp r2, r3, lsr r4
        cmp r2, r3, asr r4
        cmp r2, r3, ror r4
        cmn r2, 0
        cmn r2, 255
        cmn r2, 0xff000000
        cmn r2, r3
        cmn r2, r3, lsl 5
        cmn r2, r3, lsr 32
        cmn r2, r3, asr 7
        cmn r2, r3, ror 9
        cmn r2, r3, rrx
        cmn r2, r3, lsl r4
        cmn r2, r3, lsr r4
        cmn r2, r3, asr r4
        cmn r2, r3, ror r4
    }
#endif
    return 0;
}
