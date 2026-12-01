// ARM every condition code on branches.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x0AFFFFFE 0x1AFFFFFE 0x2AFFFFFE 0x3AFFFFFE 0x4AFFFFFE 0x5AFFFFFE
// EXPECT_WORDS: 0x6AFFFFFE 0x7AFFFFFE 0x8AFFFFFE 0x9AFFFFFE 0xAAFFFFFE 0xBAFFFFFE
// EXPECT_WORDS: 0xCAFFFFFE 0xDAFFFFFE 0xEAFFFFFE 0x2AFFFFFE 0x3AFFFFFE 0x0BFFFFFF
// EXPECT_WORDS: 0x1BFFFFFF 0x2BFFFFFF 0x3BFFFFFF 0x4BFFFFFF 0x5BFFFFFF 0x6BFFFFFF
// EXPECT_WORDS: 0x7BFFFFFF 0x8BFFFFFF 0x9BFFFFFF 0xABFFFFFF 0xBBFFFFFF 0xCBFFFFFF
// EXPECT_WORDS: 0xDBFFFFFF 0xEBFFFFFF 0x012FFF1E 0x112FFF1E 0x212FFF1E 0x312FFF1E
// EXPECT_WORDS: 0x412FFF1E 0x512FFF1E 0x612FFF1E 0x712FFF1E 0x812FFF1E 0x912FFF1E
// EXPECT_WORDS: 0xA12FFF1E 0xB12FFF1E 0xC12FFF1E 0xD12FFF1E 0xE12FFF1E 0x012FFF32
// EXPECT_WORDS: 0x112FFF32 0x212FFF32 0x312FFF32 0x412FFF32 0x512FFF32 0x612FFF32
// EXPECT_WORDS: 0x712FFF32 0x812FFF32 0x912FFF32 0xA12FFF32 0xB12FFF32 0xC12FFF32
// EXPECT_WORDS: 0xD12FFF32 0xE12FFF32 0x012FFF22 0x112FFF22 0x212FFF22 0x312FFF22
// EXPECT_WORDS: 0x412FFF22 0x512FFF22 0x612FFF22 0x712FFF22 0x812FFF22 0x912FFF22
// EXPECT_WORDS: 0xA12FFF22 0xB12FFF22 0xC12FFF22 0xD12FFF22 0xE12FFF22
int main() {
#if defined(__ARMV7A__)
    asm {
        L0: beq L0
        L1: bne L1
        L2: bcs L2
        L3: bcc L3
        L4: bmi L4
        L5: bpl L5
        L6: bvs L6
        L7: bvc L7
        L8: bhi L8
        L9: bls L9
        L10: bge L10
        L11: blt L11
        L12: bgt L12
        L13: ble L13
        L14: bal L14
        L15: bhs L15
        L16: blo L16
        bleq L17
        L17:
        blne L18
        L18:
        blcs L19
        L19:
        blcc L20
        L20:
        blmi L21
        L21:
        blpl L22
        L22:
        blvs L23
        L23:
        blvc L24
        L24:
        blhi L25
        L25:
        blls L26
        L26:
        blge L27
        L27:
        bllt L28
        L28:
        blgt L29
        L29:
        blle L30
        L30:
        blal L31
        L31:
        bxeq lr
        bxne lr
        bxcs lr
        bxcc lr
        bxmi lr
        bxpl lr
        bxvs lr
        bxvc lr
        bxhi lr
        bxls lr
        bxge lr
        bxlt lr
        bxgt lr
        bxle lr
        bxal lr
        blxeq r2
        blxne r2
        blxcs r2
        blxcc r2
        blxmi r2
        blxpl r2
        blxvs r2
        blxvc r2
        blxhi r2
        blxls r2
        blxge r2
        blxlt r2
        blxgt r2
        blxle r2
        blxal r2
        bxjeq r2
        bxjne r2
        bxjcs r2
        bxjcc r2
        bxjmi r2
        bxjpl r2
        bxjvs r2
        bxjvc r2
        bxjhi r2
        bxjls r2
        bxjge r2
        bxjlt r2
        bxjgt r2
        bxjle r2
        bxjal r2
    }
#endif
    return 0;
}
