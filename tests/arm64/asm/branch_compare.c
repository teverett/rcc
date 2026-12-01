// AArch64 cbz/cbnz/tbz/tbnz.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xB4000041 0xD503201F 0x34000041 0xD503201F 0xD503201F 0xB4FFFFFE
// EXPECT_WORDS: 0xB400003F 0xB5000041 0xD503201F 0x35000041 0xD503201F 0xD503201F
// EXPECT_WORDS: 0xB5FFFFFE 0xB500003F 0x36000041 0xD503201F 0x36F80041 0xD503201F
// EXPECT_WORDS: 0x36000041 0xD503201F 0x36F80041 0xD503201F 0xB6000041 0xD503201F
// EXPECT_WORDS: 0xB6F8005E 0xD503201F 0xD503201F 0x362FFFE2 0x37000041 0xD503201F
// EXPECT_WORDS: 0x37F80041 0xD503201F 0x37000041 0xD503201F 0x37F80041 0xD503201F
// EXPECT_WORDS: 0xB7000041 0xD503201F 0xB7F8005E 0xD503201F 0xD503201F 0x372FFFE2
int main() {
#if defined(__aarch64__)
    asm {
        cbz x1, T0
        nop
        T0:
        cbz w1, T1
        nop
        T1:
        T2:
        nop
        cbz x30, T2
        cbz xzr, T3
        T3:
        cbnz x1, T4
        nop
        T4:
        cbnz w1, T5
        nop
        T5:
        T6:
        nop
        cbnz x30, T6
        cbnz xzr, T7
        T7:
        tbz w1, 0, T8
        nop
        T8:
        tbz w1, 31, T9
        nop
        T9:
        tbz x1, 0, T10
        nop
        T10:
        tbz x1, 31, T11
        nop
        T11:
        tbz x1, 32, T12
        nop
        T12:
        tbz x30, 63, T13
        nop
        T13:
        T14:
        nop
        tbz x2, 5, T14
        tbnz w1, 0, T15
        nop
        T15:
        tbnz w1, 31, T16
        nop
        T16:
        tbnz x1, 0, T17
        nop
        T17:
        tbnz x1, 31, T18
        nop
        T18:
        tbnz x1, 32, T19
        nop
        T19:
        tbnz x30, 63, T20
        nop
        T20:
        T21:
        nop
        tbnz x2, 5, T21
    }
#endif
    return 0;
}
