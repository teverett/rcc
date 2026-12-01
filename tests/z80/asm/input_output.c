// Z80 Input/output: IN A,(n) DB n; IN r,(C) = ED 01 rrr 000; OUT (n),A D3 n; OUT (C),r = ED 01 rrr 001.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xDB 0xFE 0xDB 0x00 0xD3 0xFE 0xD3 0xFF 0xED 0x40 0xED 0x41 0xED 0x48 0xED 0x49 0xED 0x50 0xED 0x51 0xED 0x58 0xED 0x59
// EXPECT_BYTES: 0xED 0x60 0xED 0x61 0xED 0x68 0xED 0x69 0xED 0x78 0xED 0x79 0xED 0xA2 0xED 0xB2 0xED 0xAA 0xED 0xBA 0xED 0xA3 0xED 0xB3
// EXPECT_BYTES: 0xED 0xAB 0xED 0xBB
int main() {
#if defined(__Z80__)
    asm {
        in a, [254]
        in a, [0]
        out [254], a
        out [255], a
        in b, [c]
        out [c], b
        in c, [c]
        out [c], c
        in d, [c]
        out [c], d
        in e, [c]
        out [c], e
        in h, [c]
        out [c], h
        in l, [c]
        out [c], l
        in a, [c]
        out [c], a
        ini
        inir
        ind
        indr
        outi
        otir
        outd
        otdr
    }
#endif
    return 0;
}
