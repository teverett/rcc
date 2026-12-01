// Z80 8-bit load: LD r,n / LD (HL),n = 00 rrr 110, n.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x06 0x14 0x0E 0x15 0x16 0x16 0x1E 0x17 0x26 0x18 0x2E 0x19 0x36 0x1A 0x3E 0x1B 0x36 0xFF 0x3E 0xFF 0x06 0x80 0x0E 0xFF
int main() {
#if defined(__Z80__)
    asm {
        ld b, 20
        ld c, 21
        ld d, 22
        ld e, 23
        ld h, 24
        ld l, 25
        ld m, 26
        ld a, 27
        ld [hl], 255
        ld a, -1
        ld b, -128
        ld c, 0xFF
    }
#endif
    return 0;
}
