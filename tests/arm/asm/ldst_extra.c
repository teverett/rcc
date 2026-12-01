// ARM halfword and signed-byte loads/stores, including unprivileged forms.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1D210B0 0xE1D21FBF 0xE1521FBF 0xE19210B3 0xE11210B3 0xE1F210B8
// EXPECT_WORDS: 0xE13210B3 0xE0D210B8 0xE05210B8 0xE09210B3 0xE01210B3 0xE1C210B0
// EXPECT_WORDS: 0xE1C21FBF 0xE1421FBF 0xE18210B3 0xE10210B3 0xE1E210B8 0xE12210B3
// EXPECT_WORDS: 0xE0C210B8 0xE04210B8 0xE08210B3 0xE00210B3 0xE1D210D0 0xE1D21FDF
// EXPECT_WORDS: 0xE1521FDF 0xE19210D3 0xE11210D3 0xE1F210D8 0xE13210D3 0xE0D210D8
// EXPECT_WORDS: 0xE05210D8 0xE09210D3 0xE01210D3 0xE1D210F0 0xE1D21FFF 0xE1521FFF
// EXPECT_WORDS: 0xE19210F3 0xE11210F3 0xE1F210F8 0xE13210F3 0xE0D210F8 0xE05210F8
// EXPECT_WORDS: 0xE09210F3 0xE01210F3 0xE1DF10B0 0xE320F000 0xE1DF10D0 0xE320F000
// EXPECT_WORDS: 0xE1DF10F0 0xE320F000 0xE0F210B4 0xE07210B4 0xE0B210B3 0xE03210B3
// EXPECT_WORDS: 0xE0F210B0 0xE0E210B4 0xE06210B4 0xE0A210B3 0xE02210B3 0xE0E210B0
// EXPECT_WORDS: 0xE0F210D4 0xE07210D4 0xE0B210D3 0xE03210D3 0xE0F210D0 0xE0F210F4
// EXPECT_WORDS: 0xE07210F4 0xE0B210F3 0xE03210F3 0xE0F210F0
int main() {
#if defined(__ARMV7A__)
    asm {
        ldrh r1, [r2]
        ldrh r1, [r2+255]
        ldrh r1, [r2-255]
        ldrh r1, [r2+r3]
        ldrh r1, [r2-r3]
        ldrh r1, wb [r2+8]
        ldrh r1, wb [r2-r3]
        ldrh r1, [r2], 8
        ldrh r1, [r2], -8
        ldrh r1, [r2], r3
        ldrh r1, [r2], -r3
        strh r1, [r2]
        strh r1, [r2+255]
        strh r1, [r2-255]
        strh r1, [r2+r3]
        strh r1, [r2-r3]
        strh r1, wb [r2+8]
        strh r1, wb [r2-r3]
        strh r1, [r2], 8
        strh r1, [r2], -8
        strh r1, [r2], r3
        strh r1, [r2], -r3
        ldrsb r1, [r2]
        ldrsb r1, [r2+255]
        ldrsb r1, [r2-255]
        ldrsb r1, [r2+r3]
        ldrsb r1, [r2-r3]
        ldrsb r1, wb [r2+8]
        ldrsb r1, wb [r2-r3]
        ldrsb r1, [r2], 8
        ldrsb r1, [r2], -8
        ldrsb r1, [r2], r3
        ldrsb r1, [r2], -r3
        ldrsh r1, [r2]
        ldrsh r1, [r2+255]
        ldrsh r1, [r2-255]
        ldrsh r1, [r2+r3]
        ldrsh r1, [r2-r3]
        ldrsh r1, wb [r2+8]
        ldrsh r1, wb [r2-r3]
        ldrsh r1, [r2], 8
        ldrsh r1, [r2], -8
        ldrsh r1, [r2], r3
        ldrsh r1, [r2], -r3
        ldrh r1, L44
        nop
        L44:
        ldrsb r1, L45
        nop
        L45:
        ldrsh r1, L46
        nop
        L46:
        ldrht r1, [r2], 4
        ldrht r1, [r2], -4
        ldrht r1, [r2], r3
        ldrht r1, [r2], -r3
        ldrht r1, [r2]
        strht r1, [r2], 4
        strht r1, [r2], -4
        strht r1, [r2], r3
        strht r1, [r2], -r3
        strht r1, [r2]
        ldrsbt r1, [r2], 4
        ldrsbt r1, [r2], -4
        ldrsbt r1, [r2], r3
        ldrsbt r1, [r2], -r3
        ldrsbt r1, [r2]
        ldrsht r1, [r2], 4
        ldrsht r1, [r2], -4
        ldrsht r1, [r2], r3
        ldrsht r1, [r2], -r3
        ldrsht r1, [r2]
    }
#endif
    return 0;
}
