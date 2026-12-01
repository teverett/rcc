// Z80 16-bit load: LD dd,nn = 00 dd0 001; LD IX/IY,nn = DD/FD 21.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x01 0xE8 0x03 0x11 0xE9 0x03 0x21 0xEA 0x03 0x31 0xEB 0x03 0x21 0xFF 0xFF 0x11 0x00 0x80 0xDD 0x21 0x34 0x12 0xFD 0x21
// EXPECT_BYTES: 0xCD 0xAB
int main() {
#if defined(__Z80__)
    asm {
        ld bc, 1000
        ld de, 1001
        ld hl, 1002
        ld sp, 1003
        ld hl, -1
        ld de, -32768
        ld ix, 0x1234
        ld iy, 0xABCD
    }
#endif
    return 0;
}
