// Z80 16-bit arithmetic: ADD IX,pp = DD 00 pp1 001 (pp = BC DE IX SP); ADD IY,rr = FD ....
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xDD 0x09 0xDD 0x19 0xDD 0x29 0xDD 0x39 0xFD 0x09 0xFD 0x19 0xFD 0x29 0xFD 0x39
int main() {
#if defined(__Z80__)
    asm {
        add ix, bc
        add ix, de
        add ix, ix
        add ix, sp
        add iy, bc
        add iy, de
        add iy, iy
        add iy, sp
    }
#endif
    return 0;
}
