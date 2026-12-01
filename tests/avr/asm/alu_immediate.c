// AVR register-immediate ALU ops (r16-r31 only), including negative and 'imm' forms.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xE50A 0xEFFF 0x350A 0x3FFF 0x550A 0x5FFF 0x450A 0x4FFF 0x750A 0x7FFF 0x650A 0x6FFF
// EXPECT_WORDS: 0x650A 0x6FFF 0x7A05 0x70F0 0xEF4F 0x5850 0xEF6F
int main() {
#if defined(__AVR__)
    asm {
        ldi r16, 0x5A
        ldi r31, imm 255
        cpi r16, 0x5A
        cpi r31, imm 255
        subi r16, 0x5A
        subi r31, imm 255
        sbci r16, 0x5A
        sbci r31, imm 255
        andi r16, 0x5A
        andi r31, imm 255
        ori r16, 0x5A
        ori r31, imm 255
        sbr r16, 0x5A
        sbr r31, imm 255
        cbr r16, 0x5A
        cbr r31, imm 255
        ldi r20, -1
        subi r21, -128
        ser r22
    }
#endif
    return 0;
}
