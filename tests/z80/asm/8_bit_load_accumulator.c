// Z80 8-bit load: accumulator through BC/DE/(nn), and I/R.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x0A 0x1A 0x3A 0x34 0x12 0x02 0x12 0x32 0x00 0x80 0xED 0x57 0xED 0x5F 0xED 0x47 0xED 0x4F
int main() {
#if defined(__Z80__)
    asm {
        ld a, [bc]
        ld a, [de]
        ld a, [0x1234]
        ld [bc], a
        ld [de], a
        ld [0x8000], a
        ld a, i
        ld a, r
        ld i, a
        ld r, a
    }
#endif
    return 0;
}
