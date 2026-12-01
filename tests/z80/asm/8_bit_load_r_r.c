// Z80 8-bit load: LD r,r' / LD r,(HL) / LD (HL),r = 01 rrr r'r'r'; 01 110 110 is HALT.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x40 0x41 0x42 0x43 0x44 0x45 0x46 0x47 0x48 0x49 0x4A 0x4B 0x4C 0x4D 0x4E 0x4F 0x50 0x51 0x52 0x53 0x54 0x55 0x56 0x57
// EXPECT_BYTES: 0x58 0x59 0x5A 0x5B 0x5C 0x5D 0x5E 0x5F 0x60 0x61 0x62 0x63 0x64 0x65 0x66 0x67 0x68 0x69 0x6A 0x6B 0x6C 0x6D 0x6E 0x6F
// EXPECT_BYTES: 0x70 0x71 0x72 0x73 0x74 0x75 0x77 0x78 0x79 0x7A 0x7B 0x7C 0x7D 0x7E 0x7F 0x7E 0x70
int main() {
#if defined(__Z80__)
    asm {
        ld b, b
        ld b, c
        ld b, d
        ld b, e
        ld b, h
        ld b, l
        ld b, m
        ld b, a
        ld c, b
        ld c, c
        ld c, d
        ld c, e
        ld c, h
        ld c, l
        ld c, m
        ld c, a
        ld d, b
        ld d, c
        ld d, d
        ld d, e
        ld d, h
        ld d, l
        ld d, m
        ld d, a
        ld e, b
        ld e, c
        ld e, d
        ld e, e
        ld e, h
        ld e, l
        ld e, m
        ld e, a
        ld h, b
        ld h, c
        ld h, d
        ld h, e
        ld h, h
        ld h, l
        ld h, m
        ld h, a
        ld l, b
        ld l, c
        ld l, d
        ld l, e
        ld l, h
        ld l, l
        ld l, m
        ld l, a
        ld m, b
        ld m, c
        ld m, d
        ld m, e
        ld m, h
        ld m, l
        ld m, a
        ld a, b
        ld a, c
        ld a, d
        ld a, e
        ld a, h
        ld a, l
        ld a, m
        ld a, a
        ld a, [hl]
        ld [hl], b
    }
#endif
    return 0;
}
