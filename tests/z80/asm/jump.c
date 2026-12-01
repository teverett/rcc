// Z80 Jump: JP nn C3; JP cc,nn = 11 ccc 010; JP (HL) E9; JP (IX)/(IY) DD/FD E9.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xC3 0x34 0x12 0xC2 0x00 0x01 0xCA 0x00 0x02 0xD2 0x00 0x03 0xDA 0x00 0x04 0xE2 0x00 0x05 0xEA 0x00 0x06 0xF2 0x00 0x07
// EXPECT_BYTES: 0xFA 0x00 0x08 0xE9 0xDD 0xE9 0xFD 0xE9
int main() {
#if defined(__Z80__)
    asm {
        jp 0x1234
        jp nz, 256
        jp z, 512
        jp nc, 768
        jp c, 1024
        jp po, 1280
        jp pe, 1536
        jp p, 1792
        jp m, 2048
        jp [hl]
        jp [ix]
        jp [iy]
    }
#endif
    return 0;
}
