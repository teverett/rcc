// W65C02S: the eight conditional branches and BRA.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0x10 0xFE 0x30 0xFE 0x50 0xFE 0x70 0xFE 0x90 0xFE 0xB0 0xFE 0xD0 0xFE 0xF0 0xFE
// EXPECT_BYTES: 0x80 0xFE
int main() {
#if defined(__65C02__)
    asm {
    L1:
        bpl L1
    L2:
        bmi L2
    L3:
        bvc L3
    L4:
        bvs L4
    L5:
        bcc L5
    L6:
        bcs L6
    L7:
        bne L7
    L8:
        beq L8
    L9:
        bra L9
    }
#endif
    return 0;
}
