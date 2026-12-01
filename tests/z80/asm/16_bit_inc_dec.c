// Z80 16-bit INC/DEC: INC ss = 00 ss0 011, DEC ss = 00 ss1 011; INC/DEC IX/IY = DD/FD 23/2B.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x03 0x0B 0x13 0x1B 0x23 0x2B 0x33 0x3B 0xDD 0x23 0xDD 0x2B 0xFD 0x23 0xFD 0x2B
int main() {
#if defined(__Z80__)
    asm {
        inc bc
        dec bc
        inc de
        dec de
        inc hl
        dec hl
        inc sp
        dec sp
        inc ix
        dec ix
        inc iy
        dec iy
    }
#endif
    return 0;
}
