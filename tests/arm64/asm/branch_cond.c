// AArch64 b.cond.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x54000040 0xD503201F 0x54000041 0xD503201F 0x54000042 0xD503201F
// EXPECT_WORDS: 0x54000042 0xD503201F 0x54000043 0xD503201F 0x54000043 0xD503201F
// EXPECT_WORDS: 0x54000044 0xD503201F 0x54000045 0xD503201F 0x54000046 0xD503201F
// EXPECT_WORDS: 0x54000047 0xD503201F 0x54000048 0xD503201F 0x54000049 0xD503201F
// EXPECT_WORDS: 0x5400004A 0xD503201F 0x5400004B 0xD503201F 0x5400004C 0xD503201F
// EXPECT_WORDS: 0x5400004D 0xD503201F 0x5400004E 0xD503201F 0x5400004F 0xD503201F
// EXPECT_WORDS: 0xD503201F 0x54FFFFE0
int main() {
#if defined(__aarch64__)
    asm {
        b.eq T0
        nop
        T0:
        b.ne T1
        nop
        T1:
        b.cs T2
        nop
        T2:
        b.hs T3
        nop
        T3:
        b.cc T4
        nop
        T4:
        b.lo T5
        nop
        T5:
        b.mi T6
        nop
        T6:
        b.pl T7
        nop
        T7:
        b.vs T8
        nop
        T8:
        b.vc T9
        nop
        T9:
        b.hi T10
        nop
        T10:
        b.ls T11
        nop
        T11:
        b.ge T12
        nop
        T12:
        b.lt T13
        nop
        T13:
        b.gt T14
        nop
        T14:
        b.le T15
        nop
        T15:
        b.al T16
        nop
        T16:
        b.nv T17
        nop
        T17:
        T18:
        nop
        b.eq T18
    }
#endif
    return 0;
}
