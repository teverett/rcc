// Z80 8-bit INC/DEC: INC r = 00 rrr 100, DEC r = 00 rrr 101; (IX+d)/(IY+d) = DD/FD 34/35 d.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x04 0x0C 0x14 0x1C 0x24 0x2C 0x34 0x3C 0x34 0xDD 0x34 0x07 0xFD 0x34 0xF9 0x05 0x0D 0x15 0x1D 0x25 0x2D 0x35 0x3D 0x35
// EXPECT_BYTES: 0xDD 0x35 0x07 0xFD 0x35 0xF9
int main() {
#if defined(__Z80__)
    asm {
        inc b
        inc c
        inc d
        inc e
        inc h
        inc l
        inc m
        inc a
        inc [hl]
        inc [ix+7]
        inc [iy-7]
        dec b
        dec c
        dec d
        dec e
        dec h
        dec l
        dec m
        dec a
        dec [hl]
        dec [ix+7]
        dec [iy-7]
    }
#endif
    return 0;
}
