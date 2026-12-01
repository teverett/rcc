// Z80 Block transfer and search: ED 101 x y 0zz.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xED 0xA0 0xED 0xB0 0xED 0xA8 0xED 0xB8 0xED 0xA1 0xED 0xB1 0xED 0xA9 0xED 0xB9
int main() {
#if defined(__Z80__)
    asm {
        ldi
        ldir
        ldd
        lddr
        cpi
        cpir
        cpd
        cpdr
    }
#endif
    return 0;
}
