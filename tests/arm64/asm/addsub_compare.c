// AArch64 cmp/cmn aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF100003F 0xF13FFC3F 0xF140043F 0x71001C3F 0xF10023FF 0x710023FF
// EXPECT_WORDS: 0xB100143F 0xF140143F 0xEB02003F 0x6B02003F 0xEB020C3F 0xEB82FC3F
// EXPECT_WORDS: 0x6B427C3F 0xEB0203FF 0xEB22003F 0xEB22C83F 0xEB22E03F 0xEB2263FF
// EXPECT_WORDS: 0xEB226BFF 0x6B22243F 0x6B2243FF 0xB100003F 0xB13FFC3F 0xB140043F
// EXPECT_WORDS: 0x31001C3F 0xB10023FF 0x310023FF 0xF100143F 0xB140143F 0xAB02003F
// EXPECT_WORDS: 0x2B02003F 0xAB020C3F 0xAB82FC3F 0x2B427C3F 0xAB0203FF 0xAB22003F
// EXPECT_WORDS: 0xAB22C83F 0xAB22E03F 0xAB2263FF 0xAB226BFF 0x2B22243F 0x2B2243FF
int main() {
#if defined(__aarch64__)
    asm {
        cmp x1, 0
        cmp x1, 4095
        cmp x1, 1, lsl 12
        cmp w1, 7
        cmp sp, 8
        cmp wsp, 8
        cmp x1, -5
        cmp x1, 0x5000
        cmp x1, x2
        cmp w1, w2
        cmp x1, x2, lsl 3
        cmp x1, x2, asr 63
        cmp w1, w2, lsr 31
        cmp xzr, x2
        cmp x1, w2, uxtb
        cmp x1, w2, sxtw 2
        cmp x1, x2, sxtx
        cmp sp, x2
        cmp sp, x2, lsl 2
        cmp w1, w2, uxth 1
        cmp wsp, w2
        cmn x1, 0
        cmn x1, 4095
        cmn x1, 1, lsl 12
        cmn w1, 7
        cmn sp, 8
        cmn wsp, 8
        cmn x1, -5
        cmn x1, 0x5000
        cmn x1, x2
        cmn w1, w2
        cmn x1, x2, lsl 3
        cmn x1, x2, asr 63
        cmn w1, w2, lsr 31
        cmn xzr, x2
        cmn x1, w2, uxtb
        cmn x1, w2, sxtw 2
        cmn x1, x2, sxtx
        cmn sp, x2
        cmn sp, x2, lsl 2
        cmn w1, w2, uxth 1
        cmn wsp, w2
    }
#endif
    return 0;
}
