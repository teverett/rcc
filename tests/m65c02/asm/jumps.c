// W65C02S: JMP abs/(abs)/(abs,X), JSR, RTS, RTI, BRK.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0x4C 0x34 0x12 0x6C 0x34 0x12 0x7C 0x34 0x12 0x20 0x34 0x12 0x60 0x40 0x00
int main() {
#if defined(__65C02__)
    asm {
        jmp 0x1234
        jmp (0x1234)
        jmp (0x1234+x)
        jsr 0x1234
        rts
        rti
        brk
    }
#endif
    return 0;
}
