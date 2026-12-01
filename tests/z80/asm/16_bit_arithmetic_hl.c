// Z80 16-bit arithmetic: ADD HL,ss = 00 ss1 001; ADC HL,ss = ED 01 ss1 010; SBC HL,ss = ED 01 ss0 010.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x09 0xED 0x4A 0xED 0x42 0x19 0xED 0x5A 0xED 0x52 0x29 0xED 0x6A 0xED 0x62 0x39 0xED 0x7A 0xED 0x72
int main() {
#if defined(__Z80__)
    asm {
        add hl, bc
        adc hl, bc
        sbc hl, bc
        add hl, de
        adc hl, de
        sbc hl, de
        add hl, hl
        adc hl, hl
        sbc hl, hl
        add hl, sp
        adc hl, sp
        sbc hl, sp
    }
#endif
    return 0;
}
