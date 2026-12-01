// W65C02S: forward branches, BRA over two bytes, and BBR/BBS with a forward target (the
// displacement counts from the end of the three-byte instruction).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0xD0 0x01 0xEA 0x80 0x02 0xEA 0xEA 0x3F 0x12 0x01 0xEA 0x8F 0x12 0xFD 0x0F 0x12
// EXPECT_BYTES: 0xFA
int main() {
#if defined(__65C02__)
    asm {
        bne L1
        nop
    L1:
        bra L2
        nop
        nop
    L2:
        bbr3 0x12, L3
        nop
    L3:
        bbs0 0x12, L3
        bbr0 0x12, L3
    }
#endif
    return 0;
}
